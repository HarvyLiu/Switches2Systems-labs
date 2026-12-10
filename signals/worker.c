/* worker: works in rounds of one second until Ctrl-C, then stops cleanly. */
#include <stdio.h>
#include <unistd.h>

#include "sig.h"

int main(void) {
  if (install(SIGINT, on_int) != 0) {
    perror("sigaction");
    return 1;
  }
  int rounds = 0;
  while (!got_int) {
    rounds++;
    printf("working: round %d\n", rounds);
    sleep(1);
  }
  printf("Ctrl-C caught after %d rounds: saving and stopping\n", rounds);
  return 0;
}
