#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[]){
    uint timestamp = gettime();
    printf("Current timestamp: %d seconds\n", (int)timestamp);
    exit(0);
}
