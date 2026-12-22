
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <fcntl.h>
#include <unistd.h>
#include <limits.h>

static float (*sin_int)(float, float, float);
static char *(*conv)(int x);

int main(int argc, char *argv[]) {

    if(argc < 2) {
        puts("Invalid Input! Try ./app2 0\nOR ./app2 1 a(float) b(float) e(float)\nOR ./app2 2 x(int)");
        return -1;
    }

    void* library = NULL;

    {
        int lc = open("lc", O_CREAT | O_RDONLY);
        if(lc < 0) {
            puts("Error!1");
            return -1;
        }
        char buf[4096];
        int n;
        while(n = read(lc, buf, sizeof(buf)-1) > 0){
            buf[n] = '\0';
        }

        

        int mode = strtol(buf, NULL, 10);

        if(mode == 0) {
            
            close(lc);
            library = dlopen("./first_lib.so", RTLD_LOCAL | RTLD_NOW);
            if(*argv[1] == '0') {
                int lc = open("lc", O_WRONLY);
                if(lc < 0) {
                    puts("Error!2");
                    return -1;
                }
                char buf2[] = "1";

                write(lc, buf2, sizeof(buf2));
                puts("second lib");//переключилось на вторую
            
                close(lc);
                return 0;
            }
        }
        else if(mode == 1) {
            close(lc);
            library = dlopen("./second_lib.so", RTLD_LOCAL | RTLD_NOW);
            if(*argv[1] == '0') {
                int lc = open("lc", O_WRONLY);
                if(lc < 0) {
                    puts("Error!3");
                    return -1;
                }
                char buf2[] = "0";

                write(lc, buf2, sizeof(buf2));
                puts("first lib");//переключилось на первую
            
                close(lc);
                return 0;
            }
        }
        else{
            puts("Error!lc");
            return -1;
        }
    }

    if(library == NULL) {
        puts(dlerror());
        return -1;
    }

    if(*argv[1] == '1') {



        float a, b, e;

        if(argc != 5) {
            puts("Error! Correct input: ./app2 1 a(float) b(float) e(float)");
            return -1;
        }

        a = strtof(argv[2], NULL);
        b = strtof(argv[3], NULL);
        e = strtof(argv[4], NULL);

        if(isinf(a) || isinf(b) || isinf(e)) {
            puts("Invalid input!");
            return -1;
        }
        sin_int = dlsym(library, "sin_integral");

        if(sin_int == NULL) {
            puts(dlerror());
            return -1;
        }

        printf("Integral: %f\n", sin_int(a, b, e));
        dlclose(library);
        return 0;
    }
    else if(*argv[1] == '2') {
        

        if(argc != 3) {
            puts("Error! Correct input: ./app2 2 x(int)");
            return -1;
        }

        char* xtra = NULL;

        long xp = strtol(argv[2], &xtra, 10);

        if(xp > (long)INT_MAX || xp < (long)INT_MIN || xtra != NULL) {
            puts("Invalid input!");
            return -1;
        }

        int x = (int)xp;

        conv = dlsym(library, "convert");

        if(conv == NULL) {
            puts(dlerror());
            return -1;
        }

        char* res = conv(x);

        printf("%s\n", res);
        free(res);
        dlclose(library);
        return 0;
    }
    else {
        puts("Error! Correct input: ./app2 (1-integral of sin; 2-conversion to notary) args");
        puts("./app2 0 - to change library(first - rectangular integral, binary; second - trapezoid integral; ternary)");
        dlclose(library);
        return -1;
    }
    
}