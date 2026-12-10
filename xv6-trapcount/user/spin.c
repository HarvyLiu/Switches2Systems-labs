// Course test program (lab xv6-trapcount): spin computes for a while in
// user space and makes no system call until its exit(). It prints nothing.
// spin N runs N rounds (N = 10 if no number is given); one round is about
// 50 million additions.
#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int rounds = 10;
  if (argc > 1)
    rounds = atoi(argv[1]);
  volatile uint64 sum = 0;
  for (int r = 0; r < rounds; r++)
    for (uint64 i = 0; i < 50000000; i++)
      sum += i;
  exit(0);
}
