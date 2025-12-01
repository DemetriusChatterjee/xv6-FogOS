#include "kernel/types.h"
#include "user/user.h"
#include "kernel/param.h"

char*
strcat(char *dst, const char *src)
{
  char *s = dst;
  
  // Find the end of dst
  while(*s)
    s++;
  
  // Copy src to the end of dst
  while((*s++ = *src++) != 0)
    ;
  
  return dst;
}

int
main(int argc, char *argv[])
{
  // Step 2: Create three mapped memory pages
  uint64 addr1 = mmap();
  uint64 addr2 = mmap();
  uint64 addr3 = mmap();
  
  if (addr1 == (uint64)-1 || addr2 == (uint64)-1 || addr3 == (uint64)-1) {
    printf("mmap failed\n");
    exit(1);
  }
  
  // Step 3: Store test strings and print them
  strcpy((char *)addr1, "Page 1");
  strcpy((char *)addr2, "Page 2");
  strcpy((char *)addr3, "Page 3");
  
  printf("Parent: %s\n", (char *)addr1);
  printf("Parent: %s\n", (char *)addr2);
  printf("Parent: %s\n", (char *)addr3);
  
  // Step 4: Fork a child process
  int pid = fork();
  if (pid < 0) {
    printf("fork failed\n");
    exit(1);
  }
  
  if (pid == 0) {
    // Child process
    
    // Step 5: Read the strings
    printf("Child: %s\n", (char *)addr1);
    printf("Child: %s\n", (char *)addr2);
    printf("Child: %s\n", (char *)addr3);
    
    // Step 6: Modify the strings
    strcpy((char *)addr1, "Modified 1");
    strcat((char *)addr2, " - appended");
    // Leave addr3 alone
    
    // Step 9: Child forks and waits for grandchild
    int pid2 = fork();
    if (pid2 == 0) {
      // Grandchild modifies third string
      strcpy((char *)addr3, "Modified by grandchild");
      printf("Grandchild: %s\n", (char *)addr3);
      exit(0);
    } else {
      // Child waits for grandchild
      wait(0);
      printf("Child (after grandchild): %s\n", (char *)addr3);
    }
    
    exit(0);
  } else {
    // Parent waits for child
    wait(0);
    
    // Step 7-8: Print modified strings
    printf("Parent (after child): %s\n", (char *)addr1);
    printf("Parent (after child): %s\n", (char *)addr2);
    printf("Parent (after child): %s\n", (char *)addr3);
    
    exit(0);
  }
}
