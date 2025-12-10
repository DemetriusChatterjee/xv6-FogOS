#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
    printf("mmapshare between parent and child\n");
    char *addr1 = (char *) mmap();
    char *addr2 = (char *) mmap();
    char *addr3 = (char *) mmap();
    if (addr1 == (char *)-1 || addr2 == (char *)-1 || addr3 == (char *)-1) {
        printf("mmap failed\n");
        exit(1);
    }
    strcpy(addr1, "1. hello world!");
    strcpy(addr2, "2.hello world!");
    strcpy(addr3, "3.hello world!");
    printf("parent: ");
    printf("1.addr1: %s\n", addr1);
    printf("2.addr2: %s\n", addr2);
    printf("3.addr3: %s\n", addr3);
    int pid = fork();
    if (pid < 0) {
        printf("fork failed\n");
        exit(1);
    }
    if (pid == 0) {
        printf("child: ");
        printf("1.addr1: %s\n", addr1);
        printf("2.addr2: %s\n", addr2);
        printf("3.addr3: %s\n", addr3);
        strcpy(addr1, "1. hello from the child");
        strcpy(addr2, "2.hello from the child");
        int pid2 = fork();
        printf("grandchild: ");
        if (pid2 == 0) {
            strcpy(addr3, "3. hello from the grandchild");
            exit(0);
        }else{
            wait(0);
            exit(0);
        }
        exit(0);
    } else {
        wait(0);
        printf("back to parent after child: ");
        printf("1.addr1: %s\n", addr1);
        printf("2.addr2: %s\n", addr2);
        printf("3.addr3: %s\n", addr3);
        if(strcmp(addr1, "1. hello from the child") == 0 && strcmp(addr2, "2.hello from the child") == 0 && strcmp(addr3, "3.hello from the grandchild") == 0) {
            printf("mmapshare between parent and child executed successfully\n");
        } else {
            printf("mmapshare between parent and child failed\n");
        }
    }
    exit(0);
}
