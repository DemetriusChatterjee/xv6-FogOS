#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  uint64 addr = mmap();
  if (addr == (uint64)-1) {
    printf("mmap failed\n");
    exit(1);
  }
  
  printf("-> ");
  strcpy((char *)addr, "hello world!");
  printf("%s\n", (char *)addr);
  
  int pid = fork();
  if (pid < 0) {
    printf("fork failed\n");
    exit(1);
  }
  
  if (pid == 0) {
    // Child process
    strcpy((char *)addr, "hello from the child");
    exit(0);
  } else {
    // Parent process - don't wait, just pause and read
    pause(1);
    printf("-> %s\n", (char *)addr);
    exit(0);
  }
}
