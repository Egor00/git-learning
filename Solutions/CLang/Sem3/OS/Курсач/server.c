
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <sys/select.h>
#include <sys/socket.h>

//написать stop

#define PORT 8080
#define MAX_CLIENTS 20
#define MAX_GAMES 20
#define BOARD_SIZE 10
#define BUFFER_SIZE 1024
#define MAX_SHIPS 10


typedef struct {
    int x;
    int y;
} Coordinate;

typedef struct {
    Coordinate start;
    Coordinate end;
} Ship;

typedef struct {
    char login[50];
    int wins;
    int losses;
} Player;

typedef struct {
    char name[50];

    int sockets[2];
    char players[2][50];

    int boards[2][BOARD_SIZE][BOARD_SIZE];
    int shots[2][BOARD_SIZE][BOARD_SIZE];

    int current_turn;
    int player_count;
    int active;

    int ready[2];

} Game;

typedef struct {
    int socket;
    char login[50];
    int logged_in;
} Client;

Game games[MAX_GAMES];

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

int send_line(int sock, const char *msg)
{
    size_t len = strlen(msg);
    size_t sent = 0;

    while (sent < len) {
        ssize_t n = send(sock, msg + sent, len - sent, MSG_NOSIGNAL);

        if (n < 0) {
            if (errno == EINTR)
                continue;
            return 0;
        }

        if (n == 0)
            return 0;

        sent += (size_t)n;
    }

    const char newline = '\n';

    while (send(sock, &newline, 1, MSG_NOSIGNAL) < 0) {
        if (errno == EINTR)
            continue;
        return 0;
    }

    return 1;
}

int receive_line(int sock, char *buffer, size_t size)
{
    if (buffer == NULL || size < 2)
        return -1;

    size_t pos = 0;
    int overflow = 0;

    while (1) {
        char ch;
        ssize_t n = recv(sock, &ch, 1, 0);

        if (n == 0)
            return 0;

        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }

        if (ch == '\n')
            break;

        if (ch == '\r')
            continue;

        if (pos < size - 1)
            buffer[pos++] = ch;
        else
            overflow = 1;
    }

    buffer[pos] = '\0';

    return overflow ? -1 : 1;
}

void update_stats(const char *login, int win) {
    FILE *file;
    Player players[100];
    int count = 0;
    int found = 0;

    pthread_mutex_lock(&mutex);
    file = fopen("stats.txt", "r");

    if (file != NULL) {
        while (fscanf(file, "%49s %d %d", players[count].login, &players[count].wins, &players[count].losses) == 3) {
            count++;
            if (count >= 100)
                break;
        }
        fclose(file);
    }

    for (int i = 0; i < count; i++) {
        if (strcmp(players[i].login, login) == 0) {
            if (win)
                players[i].wins++;
            else
                players[i].losses++;

            found = 1;
            break;
        }
    }

    if (!found && count < 100) {
        strcpy(players[count].login, login);
        players[count].wins = win ? 1 : 0;
        players[count].losses = win ? 0 : 1;
        count++;
    }

    file = fopen("stats.txt", "w");

    if (file == NULL){
        pthread_mutex_unlock(&mutex);
        return;
    }

    for (int i = 0; i < count; i++) {
        fprintf(file, "%s %d %d\n", players[i].login, players[i].wins, players[i].losses);
    }

    fclose(file);

    pthread_mutex_unlock(&mutex);
}

void show_stats(int sock, const char *login) {
    puts("show_stats_used");
    pthread_mutex_lock(&mutex);

    FILE *file = fopen("stats.txt", "r");

    if (!file) {
        send_line(sock, "Побед: 0 | Поражений: 0");
        pthread_mutex_unlock(&mutex);
        puts("show_stats_nofile");
        return;
    }

    char file_login[50];
    int wins, losses;
    int found = 0;
    char result[BUFFER_SIZE];

    while (fscanf(file, "%49s %d %d", file_login, &wins, &losses) == 3) {
        printf("sizes: %ld %ld\n", strlen(file_login), strlen(login));
        if (strcmp(file_login, login) == 0) {
            snprintf(result, sizeof(result), "STATS %d %d", wins, losses);
            printf("%s", file_login);
            send_line(sock, result);
            found = 1;
            break;
        }
    }

    if (!found)
        puts("show_stats_notfound");
        send_line(sock, "STATS"); //там два числа принимает, так что у него ошибка будет

    fclose(file);

    pthread_mutex_unlock(&mutex);
}

void leave_game(Client *client) {
    pthread_mutex_lock(&mutex);
    for (int i = 0; i < MAX_GAMES; i++) {
        if (!games[i].active) continue;
        for (int j = 0; j < 2; j++) {
            if (games[i].sockets[j] == client->socket) {
                int other = 1 - j;
                int other_sock = games[i].sockets[other];
                games[i].active = 0;
                games[i].sockets[0] = -1;
                games[i].sockets[1] = -1;
                games[i].player_count = 0;
                pthread_mutex_unlock(&mutex);

                if (other_sock != -1)
                    send_line(other_sock, "OPPONENT_LEFT");
                return;
            }
        }
    }
    pthread_mutex_unlock(&mutex);
}

int login_client(Client *client, const char *login) {
    if (client == NULL || login == NULL)
        return 0;

    if (client->logged_in)
        return 0;

    size_t len = strlen(login);

    if (len == 0 || len >= sizeof(client->login))
        return 0;

    for (size_t i = 0; i < len; i++) {
        unsigned char ch = (unsigned char)login[i];

        if (!isalnum(ch) && ch != '_' && ch != '-') {
            return 0;
        }
    }

    pthread_mutex_lock(&mutex);

    FILE *file = fopen("stats.txt", "r");

    if (file != NULL) {
        char saved_login[50];
        int wins, losses;

        while (fscanf(file, "%49s %d %d", saved_login, &wins, &losses) == 3) {
            if (strcmp(saved_login, login) == 0) {
                fclose(file);
                strcpy(client->login, login);
                client->logged_in = 1;
                pthread_mutex_unlock(&mutex);
                return 1;
            }
        }

        fclose(file);
    }

    file = fopen("stats.txt", "a");

    if (file == NULL){
        pthread_mutex_unlock(&mutex);
        return 0;
    }

    fprintf(file, "%s 0 0\n", login);
    fclose(file);

    strcpy(client->login, login);
    client->logged_in = 1;

    pthread_mutex_unlock(&mutex);

    return 1;
}

int parse_coordinate(const char *coord, Coordinate *result) {
    if (!coord || !result)
        return 0;

    size_t len = strlen(coord);

    if (len < 2 || len > 3)
        return 0;

    char column = toupper((unsigned char)coord[0]);

    if (column < 'A' || column > 'J')
        return 0;

    if (!isdigit((unsigned char)coord[1]))
        return 0;

    if (len == 3 && !isdigit((unsigned char)coord[2]))
        return 0;

    char *end;
    long row = strtol(coord + 1, &end, 10);

    if (*end != '\0' || row < 1 || row > BOARD_SIZE)
        return 0;

    result->x = column - 'A';
    result->y = (int)row - 1;

    return 1;
}

int parse_ships(char *buffer, Ship ships[], int max_ships)
{
    if (buffer == NULL || ships == NULL)
        return -1;

    int count = 0;
    char *saveptr;
    char *token = strtok_r(buffer, " \t", &saveptr);

    while (token != NULL) {
        if (count >= max_ships)
            return -1;

        char *dash = strchr(token, '-');

        if (dash == NULL || dash == token ||
            dash[1] == '\0' || strchr(dash + 1, '-') != NULL)
            return -1;

        *dash = '\0';

        if (!parse_coordinate(token, &ships[count].start) || !parse_coordinate(dash + 1, &ships[count].end))
            return -1;

        count++;
        token = strtok_r(NULL, " \t", &saveptr);
    }

    puts("parse_ships_OK");

    return count;
}

int place_ships_on_board(int board[BOARD_SIZE][BOARD_SIZE], Ship ships[], int count) {
    if (count != MAX_SHIPS)
        return 0;

    int temp[BOARD_SIZE][BOARD_SIZE] = {0};

    for (int i = 0; i < count; i++) {
        int x1 = ships[i].start.x;
        int y1 = ships[i].start.y;
        int x2 = ships[i].end.x;
        int y2 = ships[i].end.y;

        if (x1 < 0 || x1 >= BOARD_SIZE || x2 < 0 || x2 >= BOARD_SIZE || y1 < 0 || y1 >= BOARD_SIZE || y2 < 0 || y2 >= BOARD_SIZE)
            return 0;

        if (x1 != x2 && y1 != y2)
            return 0;

        if(x1 == x2){
            if(abs(y2-y1) > 3 || abs(y2-y1) < 0) 
                return 0;
        } else if(y1 == y2) {
            if(abs(x2-x1) > 3 || abs(x2-x1) < 0) 
                return 0;
        }

        int dx = (x2 > x1) ? 1 : (x2 < x1 ? -1 : 0);
        int dy = (y2 > y1) ? 1 : (y2 < y1 ? -1 : 0);

        int x = x1;
        int y = y1;

        while (1) {
            if (temp[x][y] != 0)
                return 0;

            temp[x][y] = 1;

            if (x == x2 && y == y2)
                break;

            x += dx;
            y += dy;
        }
    }

    memcpy(board, temp, sizeof(temp));

    return 1;
}

int handle_placement(Client *client)
{
    if (client == NULL || !client->logged_in)
        return 0;

    Game *game = NULL;
    int player = -1;

    pthread_mutex_lock(&mutex);

    for (int i = 0; i < MAX_GAMES; i++) {
        if (!games[i].active)
            continue;

        for (int j = 0; j < 2; j++) {
            if (games[i].sockets[j] == client->socket) {
                game = &games[i];
                player = j;
                break;
            }
        }

        if (game != NULL)
            break;
    }

    if (game == NULL || game->player_count != 2 || game->ready[player]) {
        pthread_mutex_unlock(&mutex);
        return 0;
    }

    pthread_mutex_unlock(&mutex);

    char buffer[BUFFER_SIZE];

    if (receive_line(client->socket, buffer, sizeof(buffer)) <= 0)
        return 0;

    Ship ships[MAX_SHIPS];
    int ship_count = parse_ships(buffer, ships, MAX_SHIPS);

    if (ship_count != MAX_SHIPS)
        return 0;

    pthread_mutex_lock(&mutex);

    if (!game->active || game->ready[player]) {
        pthread_mutex_unlock(&mutex);
        return 0;
    }

    if (!place_ships_on_board(game->boards[player], ships, ship_count)) {
        pthread_mutex_unlock(&mutex);
        return 0;
    }

    game->ready[player] = 1;

    int start_game = game->ready[0] && game->ready[1];

    if (start_game)
        game->current_turn = 0;

    pthread_mutex_unlock(&mutex);

    return 1;
}

void send_board(int sock, int board[BOARD_SIZE][BOARD_SIZE]) {
    char buffer[BUFFER_SIZE];
    int pos = 0;
    int ch = 0;

    ch =  snprintf(buffer + pos, sizeof(buffer) - pos, "Ваше поле:\n");
    if(ch<0){
        puts("ERROR SEND_BOARD");
        return;
    }
    pos+=ch;

    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            ch = snprintf(buffer + pos, sizeof(buffer) - pos, "%d ", board[i][j]);
            if(ch<0){
                puts("ERROR SEND_BOARD");
                return;
            }
            pos += ch;
        }
        ch = snprintf(buffer + pos, sizeof(buffer) - pos, "\n");
        if(ch<0){
            puts("ERROR SEND_BOARD");
            return;
            }
        pos += ch;
    }

    send_line(sock, buffer);
}

int create_game(Client *client, const char *game_name)
{
    if (client == NULL || game_name == NULL)
        return 0;

    if (!client->logged_in)
        return 0;

    size_t name_len = strlen(game_name);

    if (name_len == 0 || name_len >= sizeof(games[0].name))
        return 0;

    pthread_mutex_lock(&mutex);

    for (int i = 0; i < MAX_GAMES; i++) {
        if (!games[i].active)
            continue;

        for (int j = 0; j < 2; j++) {
            if (games[i].sockets[j] == client->socket) {
                pthread_mutex_unlock(&mutex);
                return 0;
            }
        }

        if (strcmp(games[i].name, game_name) == 0) {
            pthread_mutex_unlock(&mutex);
            return 0;
        }
    }

    int free_slot = -1;

    for (int i = 0; i < MAX_GAMES; i++) {
        if (!games[i].active) {
            free_slot = i;
            break;
        }
    }

    if (free_slot == -1) {
        pthread_mutex_unlock(&mutex);
        return 0;
    }

    Game *game = &games[free_slot];

    memset(game, 0, sizeof(Game));

    strcpy(game->name, game_name);

    game->sockets[0] = client->socket;
    game->sockets[1] = -1;

    strcpy(game->players[0], client->login);
    game->players[1][0] = '\0';

    game->player_count = 1;
    game->current_turn = 0;

    game->ready[0] = 0;
    game->ready[1] = 0;

    game->active = 1;

    pthread_mutex_unlock(&mutex);

    printf("Создана игра '%s'. Игрок: %s\n", game_name, client->login);

    return 1;
}

void send_game_list(int sock)
{
    pthread_mutex_lock(&mutex);

    int count = 0;

    for (int i = 0; i < MAX_GAMES; i++) {
        if (games[i].active) {
            count++;
        }
    }

    char buffer[BUFFER_SIZE];

    snprintf(buffer, sizeof(buffer), "GAMES %d", count);
    send_line(sock, buffer);

    for (int i = 0; i < MAX_GAMES; i++) {
        if (games[i].active) {
            send_line(sock, games[i].name);
        }
    }

    pthread_mutex_unlock(&mutex);
}

int join_game(Client *client, const char *game_name)
{
    if (client == NULL || game_name == NULL)
        return 0;

    if (!client->logged_in)
        return 0;

    pthread_mutex_lock(&mutex);

    for (int i = 0; i < MAX_GAMES; i++) {
        if (!games[i].active)
            continue;

        for (int j = 0; j < 2; j++) {
            if (games[i].sockets[j] == client->socket) {
                pthread_mutex_unlock(&mutex);
                return 0;
            }
        }
    }

    Game *game = NULL;

    for (int i = 0; i < MAX_GAMES; i++) {
        if (games[i].active && strcmp(games[i].name, game_name) == 0) {
            game = &games[i];
            break;
        }
    }

    if (game == NULL) {
        pthread_mutex_unlock(&mutex);
        return 0;
    }

    if (game->player_count >= 2 || game->sockets[1] != -1) {
        pthread_mutex_unlock(&mutex);
        return 0;
    }

    game->sockets[1] = client->socket;

    snprintf(game->players[1], sizeof(game->players[1]), "%s", client->login);

    game->player_count = 2;
    game->ready[1] = 0;

    pthread_mutex_unlock(&mutex);

    printf("Игрок %s присоединился к игре %s\n", client->login, game_name);

    return 1;
}

void handle_shot_command(Client *client, int x, int y)
{
    if (client == NULL || !client->logged_in) {
        if (client != NULL)
            send_line(client->socket, "ERROR Login required");
        return;
    }

    if (x < 0 || x >= BOARD_SIZE || y < 0 || y >= BOARD_SIZE) {
        send_line(client->socket, "ERROR Invalid coordinates");
        return;
    }

    pthread_mutex_lock(&mutex);

    Game *game = NULL;
    int player = -1;

    for (int i = 0; i < MAX_GAMES; i++) {
        if (!games[i].active)
            continue;

        for (int j = 0; j < 2; j++) {
            if (games[i].sockets[j] == client->socket) {
                game = &games[i];
                player = j;
                break;
            }
        }

        if (game != NULL)
            break;
    }

    if (game == NULL) {
        pthread_mutex_unlock(&mutex);
        send_line(client->socket, "ERROR Game not found");
        return;
    }

    if (game->player_count != 2 || !game->ready[0] || !game->ready[1]) {
        pthread_mutex_unlock(&mutex);
        send_line(client->socket, "ERROR Players not ready");
        return;
    }

    if (game->current_turn != player) {
        pthread_mutex_unlock(&mutex);
        send_line(client->socket, "WAIT");
        return;
    }

    if (game->shots[player][x][y]) {
        pthread_mutex_unlock(&mutex);
        send_line(client->socket, "Already shot here");
        return;
    }

    int opponent = 1 - player;

    game->shots[player][x][y] = 1;

    int hit = 0;

    if (game->boards[opponent][x][y] == 1) {
        game->boards[opponent][x][y] = 2;
        hit = 1;
    }

    int remaining = 0;

    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (game->boards[opponent][i][j] == 1)
                remaining++;
        }
    }

    int opponent_socket = game->sockets[opponent];

    char winner_name[50];
    char loser_name[50];

    snprintf(winner_name, sizeof(winner_name), "%s", game->players[player]);

    snprintf(loser_name, sizeof(loser_name), "%s", game->players[opponent]);

    int game_finished = (remaining == 0);

    if (game_finished) {
        game->active = 0;
    } else {
        if(!hit){
            game->current_turn = opponent;
        }
        
    }

    pthread_mutex_unlock(&mutex);

    if (game_finished) {
        send_line(client->socket, "WIN");
        send_line(opponent_socket, "LOSE");

        update_stats(winner_name, 1);
        update_stats(loser_name, 0);

        printf("Игрок %s победил в игре\n", winner_name);
    } else if (hit) {
        send_line(client->socket, "HIT");
    } else {
        send_line(client->socket, "MISS");
    }

    printf("handle_shot_command_OK: winner: %s\n", winner_name);
}

void *client_thread(void *arg) {
    Client *client = (Client *)arg;

    int sock = client->socket;

    char command[BUFFER_SIZE];

    while (1) {
        int result = receive_line(sock, command, sizeof(command));

        if (result == 0)
            break;

        if(result < 0) {
            send_line(sock, "Error! Line too big! Aiaiai la nina! Mama no puede leer mucho!");
            continue;
        }

        char *saveptr;
        char *cmd = strtok_r(command, " \t", &saveptr);

        if (cmd == NULL)
            continue;

        /* LOGIN */
        if (strcmp(cmd, "LOGIN") == 0) {
            char *login = strtok_r(NULL, " \t", &saveptr);

            if (login == NULL) {
                send_line(sock, "ERROR Login required");
                continue;
            }

            if (client->logged_in) {
                send_line(sock, "ERROR Already logged in");
                continue;
            }


            if (login_client(client, login)) {
                client->logged_in = 1;
                send_line(sock, "OK");
                continue;
            } else {
                send_line(sock, "ERROR Login failed");
                continue;
            }
        }

        if (!client->logged_in) {
            send_line(sock, "ERROR Please LOGIN first");
            continue;
        }

        /* CREATE */
        if (strcmp(cmd, "CREATE") == 0) {
            char *game_name = strtok_r(NULL, " \t", &saveptr);

            if (game_name == NULL) {
                send_line(sock, "ERROR Game name required");
                continue;
            }

            if (create_game(client, game_name)) {
                send_line(sock, "OK");
            } else {
                send_line(sock, "ERROR Cannot create game");
            }

            continue;
        }

        /* LIST */
        else if (strcmp(cmd, "LIST") == 0) {
            send_game_list(sock);
        }

        /* JOIN */
        else if (strcmp(cmd, "JOIN") == 0) {
            char *game_name = strtok_r(NULL, " \t", &saveptr);

            if (game_name == NULL) {
                send_line(sock, "ERROR Game name required");
                continue;
            }

            if (join_game(client, game_name)) {
                send_line(sock, "OK");
            } else {
                send_line(sock, "ERROR Cannot join game");
            }

            continue;
        }

        /* PLACE */
        else if (strcmp(cmd, "PLACE") == 0) {
            if (handle_placement(client)) {
                send_line(sock, "OK");
            } else {
                send_line(sock, "ERROR Invalid ship placement");
            }

            continue;
        }

        /* STATUS */
        else if (strcmp(cmd, "STATUS") == 0) {
            Game* found = NULL;
            int player = -1;
            int *player_out = &player;
            pthread_mutex_lock(&mutex);
            for (int i = 0; i < MAX_GAMES; i++) {
                if (!games[i].active) continue;
                for (int j = 0; j < 2; j++) {
                    if (games[i].sockets[j] == sock) {
                        found = &games[i];
                        if (player_out) *player_out = j;
                            break;
                    }
                }
                if (found) break;

            }

            pthread_mutex_unlock(&mutex);

            if (!found) { send_line(sock, "ERROR Not in a game"); continue; }

            if (!found->ready[0] || !found->ready[1])
                send_line(sock, "WAIT");
            else if (found->current_turn == player)
                send_line(sock, "TURN");
            else
                send_line(sock, "WAIT");
        }

        /* SHOT */
        else if (strcmp(cmd, "SHOT") == 0) {
            char *x_str = strtok_r(NULL, " \t", &saveptr);
            char *y_str = strtok_r(NULL, " \t", &saveptr);

            if (x_str == NULL || y_str == NULL) {
                send_line(sock, "ERROR Coordinates required");
                continue;
            }

            char *end_x;
            char *end_y;

            long x = strtol(x_str, &end_x, 10);
            long y = strtol(y_str, &end_y, 10);

            if (*end_x != '\0' || *end_y != '\0' || x < 0 || x >= BOARD_SIZE || y < 0 || y >= BOARD_SIZE) {
                send_line(sock, "ERROR Invalid coordinates");
                continue;
            }

            handle_shot_command(client, (int)x, (int)y);
            continue;
        }

        /* STATS */
        else if (strcmp(cmd, "STATS") == 0) {
            puts("STATS_used");
            show_stats(sock, client->login);
            send_line(sock, "OK");
        }

        /* QUIT */
        else if (strcmp(cmd, "QUIT") == 0) {
            send_line(sock, "BYE");
            break;
        }

        else {
            send_line(sock, "ERROR Unknown command");
        }
    }


    leave_game(client);
    close(sock);
    free(client);

    return NULL;
}

int main() {
    int server_socket;
    struct sockaddr_in server_addr;

    memset(&server_addr, 0, sizeof(server_addr));

    srand(time(NULL));

    memset(games, 0, sizeof(games));

    server_socket = socket(AF_INET, SOCK_STREAM, 0);

    if (server_socket < 0) {
        perror("Ошибка создания сокета");
        return 1;
    }

    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {

        perror("Ошибка bind");
        close(server_socket);
        return 1;
    }
    //переводит socket в режим прослушивания. ставит соединения в очередь до наполнения backlog(MAX_CLIENTS)
    /*SYN-очередь — соединения, прошедшие SYN, но ещё не завершившие handshake (полу-открытые).

Accept-очередь — полностью установленные соединения, ждущие вызова accept().*/
    if (listen(server_socket, MAX_CLIENTS) < 0) {//чтобы работал accept и сервер стал пассивным(не клиентским)
        perror("Ошибка listen");
        close(server_socket);
        return 1;
    }

    printf("Сервер Морской бой запущен!\n");
    printf("Порт: %d\n", PORT);

    int running = 1;

    while (running) {

        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(server_socket, &read_fds);
        FD_SET(STDIN_FILENO, &read_fds);

        int max_fd = (server_socket > STDIN_FILENO) ? server_socket : STDIN_FILENO;
        int ready = select(max_fd + 1, &read_fds, NULL, NULL, NULL);

        if (ready < 0) {
            if (errno == EINTR) continue;
            perror("select");
            break;
        }

        if (FD_ISSET(STDIN_FILENO, &read_fds)) {
            char command[32];

            if (fgets(command, sizeof(command), stdin) != NULL) {
                if (strcmp(command, "stop\n") == 0) {
                    running = 0;
                    break;
                }
            }
        }


        if (FD_ISSET(server_socket, &read_fds)) {
            struct sockaddr_in client_addr;
            socklen_t client_len = sizeof(client_addr);

            int client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
            if (client_socket < 0) {
                perror("accept");
                continue;
            }

            printf("Подключен новый клиент: %s\n", inet_ntoa(client_addr.sin_addr));

            Client *client = (Client*)calloc(1, sizeof(Client));

            if (!client) {
                close(client_socket);
                continue;
            }

            client->socket = client_socket;


            pthread_t tid;

            if (pthread_create(&tid, NULL, client_thread, client) != 0) {
                close(client_socket);
                free(client);
                continue;
            }

            pthread_detach(tid);
        }
    }

    close(server_socket);
    return 0;
}
