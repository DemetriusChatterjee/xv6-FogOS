#include "kernel/types.h"
#include "user/user.h"

int main() {
  char c;
  while (read(0, &c, 1) > 0) {
    if (c >= 'A' && c <= 'Z') {
      c = c - 'A' + 'a';
    }
    write(1, &c, 1);
  }
  exit(0);  // Changed from return 0;
}
