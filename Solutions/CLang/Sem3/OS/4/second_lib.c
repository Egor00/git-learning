//second library

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <math.h>

float sin_integral(float a, float b, float e){
    if(e <= 0 || a >= b) {
        fprintf(stdout, "Error!\n");
        return 0.0f;
    }

    float sum2 = 0.0;
    float x1 = a;
    while(x1<b) {
        float x2 = (x1 + e > b) ? b : x1 + e;
        float h = x2-x1;
        float y1 = sinf(x1);
        float y2 = sinf(x2);
        sum2 += h*(y1+y2) / 2.0f;
        if(isinf(sum2)) {
            fprintf(stdout, "Error! Summary overflow!\n");
            return 0.0f;
        }
        x1+=e;
    }

    return sum2;

}

char* convert(int x){

    printf("Notation 3: ");

    char *result = (char*)calloc(128, sizeof(char));
    size_t n = 128;


    if(x == 0){
        *result = '0';
        *(result+1) = '\0';
        return result;
    }
    

    int i = 0;

    unsigned int x1 = x < 0 ? -x : x;

    while(x1 > 0) {
        if(i-2 >= n){
            if(n > INT_MAX/2) {
                puts("LIB2 2 OVERFLOW!");
                free(result);
                return "error";
            }
            char* tmp = (char*)realloc(result, n*2);
            if(tmp==NULL){
                free(tmp);
                free(result);
                puts("LIB2 2 MEMORY!");
                return "error";
            }
            n = n*2;
            result = tmp;
        }
        *(result+i++) = (x1 % 3) + '0';
        x1 /= 3;
    }

    if(x < 0){
        *(result+i++) = '-';
    }
    *(result+i) = '\0';

    i--;

    char* left = result;
    char* right = result+i;

    while(left < right){
        char tmp = *left;
        *left = *right;
        *right = tmp;

        left++;
        right--;
    }

    return result;

}
