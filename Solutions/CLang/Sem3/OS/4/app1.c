
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

static float (*sin_int)(float, float, float);

int main(int argc, char *argv[]) {

    float a, b, e;

    if(argc != 5 || *argv[1] != '1') {
        puts("Error! Correct input: ./app1 1 a(float) b(float) e(float)");
        return -1;
    }

    a = strtof(argv[2], NULL);
    b = strtof(argv[3], NULL);
    e = strtof(argv[4], NULL);

    if(isinf(a) || isinf(b) || isinf(e)) {
        puts("Invalid input!");
        return -1;
    }

    void* library = dlopen("./first_lib.so", RTLD_LOCAL | RTLD_NOW);
    
    if(library == NULL)
        puts(dlerror());
    
    sin_int = dlsym(library, "sin_integral");

    if(sin_int == NULL)
        puts(dlerror());

    printf("Rectangular Integral: %f\n", sin_int(a, b, e));
    
}