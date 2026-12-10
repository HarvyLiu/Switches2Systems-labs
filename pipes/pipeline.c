/* pipeline.c: write pipeline() here (see pipeline.h).
 *
 * The steps, in order:
 *   1. pipe(p): p[0] is the read end, p[1] the write end. Check it.
 *   2. fork the left child. In it: dup2(p[1], 1), then close both p[0] and
 *      p[1], then execvp(left[0], left). If execvp returns, it failed:
 *      perror(left[0]) and exit(127).
 *   3. fork the right child. In it: dup2(p[0], 0), close both ends,
 *      execvp(right[0], right), and the same perror and exit(127).
 *   4. In the parent: close both ends. Then waitpid for the left child and
 *      for the right child, and return the right child's exit status.
 * Check pipe and fork; if either fails, perror and return -1. */
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include "pipeline.h"

int pipeline(char *left[], char *right[]) {
  (void)left;
  (void)right;
  fprintf(stderr, "pipeline: not written yet\n");
  return -1;
}
