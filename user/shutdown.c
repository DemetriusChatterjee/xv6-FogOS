#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[]){
    printf("Shutting down....\n");
    shutdown();
    exit(0);
}
