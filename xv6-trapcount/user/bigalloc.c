// Course test program (lab xv6-trapcount): bigalloc N grows its memory by
// 64 MiB with one sbrk() and shrinks it back with another, N times (N = 4
// if no number is given), then exits. It prints nothing.
#include "kernel/types.h"
#include "user/user.h"

#define BIG (64 * 1024 * 1024)

int
main(int argc, char *argv[])
{
  int n = 4;
  if (argc > 1)
    n = atoi(argv[1]);
  for (int i = 0; i < n; i++) {
    if (sbrk(BIG) == SBRK_ERROR)
      exit(1);
    sbrk(-BIG);
  }
  exit(0);
}
