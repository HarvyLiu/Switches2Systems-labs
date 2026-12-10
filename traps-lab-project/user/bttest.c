// Course test program: bttest calls pause(1), so that a backtrace()
// call in sys_pause runs (checkpoint 2); make test runs it.

#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  pause(1);
  printf("bttest: done\n");
  exit(0);
}
