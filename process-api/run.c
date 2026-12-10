/* run.c: ./run prog arg... runs prog with its arguments, waits for it and
 * prints its exit status. */
#include <stdio.h>

#include "runcmd.h"

int main(int argc, char *argv[]) {
  if (argc < 2) {
    fprintf(stderr, "usage: %s prog [arg...]\n", argv[0]);
    return 2;
  }
  /* argv[1] is the program; &argv[1] is the array that starts there, and it
   * ends with the same NULL that ends argv. */
  int status = run_command(&argv[1]);
  printf("[%s exited with status %d]\n", argv[1], status);
  return 0;
}
