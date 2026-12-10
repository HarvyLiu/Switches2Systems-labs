// Course test program (lab xv6-trapcount): getpids N calls getpid() N
// times (N = 1 if no number is given), prints nothing and exits.
// Its system calls: N getpid()s, and exit(). The kernel prints the count.
#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int n = 1;
  if (argc > 1)
    n = atoi(argv[1]);
  for (int i = 0; i < n; i++)
    getpid();
  exit(0);
}
