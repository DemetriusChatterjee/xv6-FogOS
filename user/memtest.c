#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
 char *mem = (char *) mmap();
 if (mem == (char *)-1) {
    printf("mmap failed\n");
    exit(1);
 }
 strcpy(mem, "hello world!");
 printf("mem: %s\n", mem);
 
 int pid = fork();
 if (pid == 0) {
    strcpy(mem, "hello from the child");
    exit(0);
 } else {
    wait(0);
 }
 exit(0);
}
