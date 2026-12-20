//first library
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <math.h>

float sin_integral(float a, float b, float e){
    if(e <= 0 || a >= b) {
        fprintf(stdout, "Error!\n");
        return 0.0f;
    }
    float sum1 = 0.0;
    for(float x = a; x<b; x+=e){
        
        float h = (x + e > b) ? b - x : e;

        sum1 += sinf(x) * h;


        if(isinf(sum1)) {
            fprintf(stdout, "Error! Summary overflow!\n");
            return 0.0f;
        }
        
    }

    return sum1;

}

char *convert(int x) {

    printf("Notation 2: ");
    char *result = (char*)calloc(128, sizeof(char));
    int n =128;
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
                puts("LIB1 2 OVERFLOW!");
                free(result);
                return "error";
            }
            char* tmp = (char*)realloc(result, n*2);
            if(tmp==NULL){
                free(tmp);
                free(result);
                puts("LIB1 2 MEMORY!");
                return "error";
            }
            n = n*2;
            result = tmp;
        }
        *(result+i++) = (x1 % 2) + '0';

        x1 /= 2;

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