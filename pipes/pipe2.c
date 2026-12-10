/* pipe2: run two programs connected by a pipe.
 *
 *   ./pipe2 ls / '|' wc -l       does what   ls / | wc -l   does
 *
 * The | must be quoted, so that the shell passes it to pipe2 as a word
 * instead of building the pipe itself. You write pipeline() in pipeline.c. */
#include <stdio.h>
#include <string.h>
#include "pipeline.h"

int main(int argc, char *argv[]) {
  int bar = 0;
  for (int i = 1; i < argc; i++)
    if (strcmp(argv[i], "|") == 0) bar = i;
  if (bar <= 1 || bar == argc - 1) {
    fprintf(stderr, "usage: %s command [args...] '|' command [args...]\n", argv[0]);
    return 2;
  }
  argv[bar] = NULL; /* the left argv ends here */
  int status = pipeline(&argv[1], &argv[bar + 1]);
  return status < 0 ? 1 : status;
}
