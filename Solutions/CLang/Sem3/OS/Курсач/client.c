
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <errno.h>
#include <ctype.h>

#define PORT 8080
#define N 10
#define NAME_LEN 32
#define BUFFER_SIZE 256

void send_line(int sock, const char *message) {
    char buffer[BUFFER_SIZE];

    snprintf(buffer, sizeof(buffer), "%s\n", message);
    size_t sent = 0;
    const char* ptr = buffer;
    size_t len = strlen(buffer);
    while(sent < len){
        int n = send(sock, ptr+sent, len-sent, MSG_NOSIGNAL);
        if(n<0){
            if(errno == EINTR){
                continue;
            }
            puts("ERROR SEND");
        }
        sent += n;
    }
}

int recv_line(int sock, char *buffer, size_t size) {
    size_t i = 0;

    while (i < size - 1) {
        char c;

        int result = recv(sock, &c, 1, 0);

        if (result <= 0)
            return -1;

        if (c == '\n')
            break;

        if (c != '\r')
            buffer[i++] = c;
    }

    buffer[i] = '\0';

    return 0;
}

void print_board(char board[N][N]) {
    printf("\n    ");

    for (int i = 0; i < N; i++)
        printf("%d ", i);

    printf("\n");

    for (int i = 0; i < N; i++) {
        printf("%2d  ", i);

        for (int j = 0; j < N; j++)
            printf("%c ", board[i][j]);

        printf("\n");
    }
}

void place_ships(int sock) {
    char line[BUFFER_SIZE];
    char response[BUFFER_SIZE];

    int c;
    while ((c = getchar()) != '\n' && c != EOF);

    while (1) {
        printf("\nРАССТАНОВКА КОРАБЛЕЙ\n");
        printf("Формат: A1-A1 H2-J2 F3-F5\n");
        printf("Расположение: ");

        if (fgets(line, sizeof(line), stdin) == NULL)
            return;

        if (strchr(line, '\n') == NULL) {
            while ((c = getchar()) != '\n' && c != EOF);
            printf("Слишком длинная строка!\n");
            continue;
        }

        line[strcspn(line, "\n")] = '\0';

        send_line(sock, "PLACE");
        send_line(sock, line);

        if (recv_line(sock, response, sizeof(response)) < 0) {
            printf("Ошибка соединения с сервером!\n");
            return;
        }

        if (strcmp(response, "OK") == 0) {
            printf("\nКорабли успешно расставлены!\n");
            break;
        }

        printf("\nОшибка расстановки: %s\n", response);
    }
}

void play_game(int sock) {
    char line[BUFFER_SIZE];

    char board[N][N];

    memset(board, '.', sizeof(board));

    printf("\nИГРА НАЧАЛАСЬ!\n");

    printf("Координаты выстрела вводятся в формате X Y.\n");

    while (1) {

        send_line(sock, "STATUS");

        if (recv_line(sock, line, sizeof(line)) < 0)
            break;

        if (strcmp(line, "WAIT") == 0) {
            printf("\nОжидание хода противника...\n");
            sleep(2);
            continue;
        }

        if (strcmp(line, "WIN") == 0) {
            printf("\nПОБЕДА! Вы выиграли!\n");
            break;
        }

        if (strcmp(line, "LOSE") == 0) {
            printf("\nПОРАЖЕНИЕ! Вы проиграли.\n");
            break;
        }

        if (strcmp(line, "TURN") != 0) {
            printf("Ошибка ввода: %s\n", line);
            break;
        }

        print_board(board);

        int x, y;

        printf("\nВведите координаты выстрела (X Y): ");

        if (scanf("%d %d", &x, &y) != 2){
            printf("Неверный ввод!");
            printf("\nВведите координаты выстрела (X Y): ");
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {
             
            }
            continue;
        }

        {
                        int c;
            while ((c = getchar()) != '\n' && c != EOF) {
             
            }
        }

        if (x < 0 || x >= N || y < 0 || y >= N) {
            printf("Неверные координаты!\n");
            continue;
        }

        snprintf(line, sizeof(line), "SHOT %d %d", x, y);

        send_line(sock, line);

        if (recv_line(sock, line, sizeof(line)) < 0)
            break;

        if (strcmp(line, "HIT") == 0) {
            printf("\nПОПАДАНИЕ!\n");
            board[y][x] = 'X';
        }

        else if (strcmp(line, "MISS") == 0) {
            printf("\nМИМО!\n");
            board[y][x] = 'O';
        }

        else if (strcmp(line, "WIN") == 0) {
            printf("\nПОБЕДА! Все корабли противника уничтожены!\n");
            board[y][x] = 'X';
            break;
        }

        else {
            printf("\nОтвет сервера: %s\n", line);
        }
    }
}

void show_statistics(int sock) {
    char response[BUFFER_SIZE];

    send_line(sock, "STATS");

    if (recv_line(sock, response, sizeof(response)) < 0) {
        printf("Ошибка получения статистики.\n");
        return;
    }

    int wins = 0;
    int losses = 0;

    if(sscanf(response, "STATS %d %d", &wins, &losses) != 2) {
        printf("Ошибка получения статистики.\n");
        return;
    };

    printf("\n========== СТАТИСТИКА ==========\n");

    printf("Побед:      %d\n", wins);
    printf("Поражений:  %d\n", losses);

    printf("Всего игр:  %d\n", wins + losses);

    printf("================================\n");
}

void show_games(int sock) {
    char response[BUFFER_SIZE];

    send_line(sock, "LIST");

    if (recv_line(sock, response, sizeof(response)) < 0)
        return;

    int count = 0;

    sscanf(response, "GAMES %d", &count);

    printf("\nДОСТУПНЫЕ ИГРЫ:\n");

    if (count == 0) {
        printf("Нет доступных игр.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        if (recv_line(sock, response, sizeof(response)) < 0)
            return;

        printf("%d. %s\n", i + 1, response);
    }
}

void main_menu(int sock) {
    char command[BUFFER_SIZE];
    char response[BUFFER_SIZE];

    int choice;
    int game_started = 0;
    char str_ch[256];
    char* end = NULL;

    while (!game_started) {

        str_ch[0] = '\0';
        end = NULL;

        printf("\n========== МОРСКОЙ БОЙ ==========\n");

        printf("1. Создать игру\n");
        printf("2. Список игр\n");
        printf("3. Присоединиться к игре\n");
        printf("4. Моя статистика\n");
        printf("0. Выход\n");

        printf("=================================\n");

        printf("Выберите действие: \n");



        if(fgets(str_ch, sizeof(str_ch), stdin) == NULL) {
            printf("Ошибка! Введите номер команды!");
            continue;
        };

        choice = strtol(str_ch, &end, 10);

        if(choice > 4 || choice < 0) {
            printf("Ошибка! ВВедите корректный номер команды!");
            continue;
        }

        if (end == str_ch){
            puts("Назовите цифру, парень! Вы ошиблись!");
            continue;
        }

        switch (choice) {

            case 1: {
                char name[NAME_LEN];

                printf("Введите имя игры: ");
                fgets(name, sizeof(name)-1, stdin);

                snprintf(command, sizeof(command), "CREATE %s", name);

                

                send_line(sock, command);

                recv_line(sock, response, sizeof(response));

                if (strcmp(response, "OK") == 0) {
                    printf("\nИгра успешно создана!\n");
                    printf("Ожидайте подключения второго игрока.\n");

                    game_started = 1;
                }
                else {
                    printf("Ошибка создания игры: %s\n", response);
                }

                break;
            }

            case 2:
                show_games(sock);
                break;

            case 3: {
                char name[NAME_LEN];

                printf("Введите имя игры: ");
                fgets(name, sizeof(name)-1, stdin);

                snprintf(command, sizeof(command), "JOIN %s", name);

                send_line(sock, command);

                recv_line(sock, response, sizeof(response));

                if (strcmp(response, "OK") == 0) {
                    printf("\nВы подключились к игре!\n");

                    game_started = 1;
                }
                else {
                    printf("Ошибка подключения: %s\n", response);
                }

                break;
            }

            case 4:
                show_statistics(sock);
                break;

            case 0:
                send_line(sock, "QUIT");

                recv_line(sock, response, sizeof(response));

                close(sock);

                exit(0);
                

            default:
                printf("Неверный пункт меню!\n");
        }
    }

    

    if (game_started) {
        place_ships(sock);

        play_game(sock);

        show_statistics(sock);
    }

    send_line(sock, "QUIT");

    close(sock);
}


int main(int argc, char *argv[]) {

    char server_ip[64] = "127.0.0.1";

    if (argc > 1)
        snprintf(server_ip, sizeof(server_ip), "%s", argv[1]);

    int sock;

    struct sockaddr_in server_addr;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        perror("Ошибка создания сокета");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) != 1) {
        printf("Неверный IP-адрес сервера.\n");
        close(sock);
        return 1;
    }

    printf("Подключение к серверу %s...\n", server_ip);

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {

        perror("Ошибка подключения");

        close(sock);

        return 1;
    }

    printf("Успешное подключение к серверу!\n");

    char login[NAME_LEN];
    char command[BUFFER_SIZE];
    char response[BUFFER_SIZE];

    printf("\nВведите ваш логин: ");

    fgets(login, sizeof(login), stdin);

    snprintf(command, sizeof(command), "LOGIN %s", login);

    send_line(sock, command);

    if (recv_line(sock, response, sizeof(response)) < 0 ||
        strcmp(response, "OK") != 0) {

        printf("Ошибка авторизации: %s\n", response);

        close(sock);

        return 1;
    }

    printf("\nДобро пожаловать, %s!\n", login);

    main_menu(sock);

    return 0;
}
