#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc < 3) {
    fprintf(2, "Usage: nice <level> <command> [args...]\n");
    exit(1);
  }
  
  int nice_level = atoi(argv[1]);
  setnice(nice_level);
  
  exec(argv[2], &argv[2]);
  fprintf(2, "nice: exec %s failed\n", argv[2]);
  exit(1);
}
