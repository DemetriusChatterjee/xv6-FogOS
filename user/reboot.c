#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[]){
    printf("Rebooting....");
    reboot();
    exit(0);
}
