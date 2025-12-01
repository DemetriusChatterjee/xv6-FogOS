#include "kernel/types.h"
#include "user/user.h"
#include "kernel/param.h"

int main(int argc, char *argv[])
{
    printf("mmaptest\n");
    void *addr1 = mmap();
    void *addr2 = mmap();
    void *addr3 = mmap();
    if (addr1 == (void *)-1 || addr2 == (void *)-1 || addr3 == (void *)-1) {
        printf("mmap failed\n");
        exit(1);
    }
    printf("addr1: %p\n", addr1);
    printf("addr2: %p\n", addr2);
    printf("addr3: %p\n", addr3);
    char *str1 = (char *)addr1;
    char *str2 = (char *)addr2;
    char *str3 = (char *)addr3;
    strcpy(str1, "1. hello world!");
    strcpy(str2, "2.hello world!");
    strcpy(str3, "3.hello world!");
    printf("1.str1: %s\n", str1);
    printf("2.str2: %s\n", str2);
    printf("3.str3: %s\n", str3);
    printf("mmap for 3 pages executed successfully\n");
    exit(0);
}