#include "kernel/fcntl.h"
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define BUFSIZE 3072  // Large buffer, safe for stack

int
fgets3(char *buf, int max, int fd, char *readbuf, int *bufpos, int *buflen)
{
  int i;
  char c;
  
  for (i = 0; i + 1 < max; ) {
    // Refill buffer if empty
    if (*bufpos >= *buflen) {
      *buflen = read(fd, readbuf, BUFSIZE);
      *bufpos = 0;
      if (*buflen <= 0)
        break;
    }
    
    // Copy character from buffer
    c = readbuf[(*bufpos)++];
    buf[i++] = c;
    
    if(c == '\n' || c == '\r')
      break;
  }
  
  buf[i] = '\0';
  return i;
}

int
main(int argc, char *argv[])
{
  if (argc <= 1) {
    fprintf(2, "Usage: %s filename\n", argv[0]);
    return 1;
  }
  
  int fd = open(argv[1], O_RDONLY);
  if (fd < 0) {
    fprintf(2, "catlines_opt3: cannot open %s\n", argv[1]);
    return 1;
  }
  
  char buf[256];
  char readbuf[BUFSIZE];
  int bufpos = 0;
  int buflen = 0;
  int line_count = 0;
  
  while (fgets3(buf, 256, fd, readbuf, &bufpos, &buflen) > 0) {
    printf("Line %d: %s", line_count++, buf);
  }
  
  close(fd);
  return 0;
}
