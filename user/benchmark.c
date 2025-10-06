#include "kernel/fcntl.h"
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int pid;
  int status;
  int syscall_count;
  uint64 start, end, elapsed;

  if (argc < 2) {
    fprintf(2, "Usage: benchmark command [args...]\n");
    exit(1);
  }

  start = uptime();  // Use uptime() - returns ticks since boot
  
  pid = fork();
  if (pid < 0) {
    fprintf(2, "benchmark: fork failed\n");
    exit(1);
  }

  if (pid == 0) {
    exec(argv[1], &argv[1]);
    fprintf(2, "benchmark: exec %s failed\n", argv[1]);
    exit(1);
  } else {
    wait2(&status, &syscall_count);
    end = uptime();
    
    elapsed = end - start;  // elapsed is in ticks
    
    // Convert ticks to milliseconds (typically 10 ticks = 1 second in xv6)
    uint64 elapsed_ms = elapsed * 10;  // Adjust multiplier based on your tick rate
    
    printf("------------------\n");
    printf("Benchmark Complete\n");
    printf("Time Elapsed: %ld ms\n", elapsed_ms);
    printf("System Calls: %d\n", syscall_count);
  }

  exit(0);
}
