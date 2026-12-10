/* counter.c: print this process's ID, then add 1 to a global variable
 * three times, one second apart. Run two copies at once and compare.
 *
 *   ./counter A
 */
#include <stdio.h>
#include <unistd.h>

int count = 0; /* a global: it lives in .bss, since it starts at 0 */

int main(int argc, char *argv[]) {
  const char *name = argc > 1 ? argv[1] : "?";
  printf("%s: my process ID is %d\n", name, (int)getpid());
  for (int i = 0; i < 3; i++) {
    count = count + 1;
    printf("%s: count = %d\n", name, count);
    sleep(1);
  }
  return 0;
}
