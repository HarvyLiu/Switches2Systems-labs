/* runcmd.c: run one command in a child process and wait for it. */
#include "runcmd.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int run_command(char *argv[]) {
  /* TODO, in this order:
   *  1. fflush(stdout), so the child does not get a copy of text that is
   *     still waiting in the buffer.
   *  2. pid_t pid = fork(); if it returns -1, perror("fork") and return -1.
   *  3. In the child (pid == 0): execvp(argv[0], argv). It returns only if
   *     it failed: then perror(argv[0]) and exit(127). The child must never
   *     go on to run the rest of this function.
   *  4. In the parent: waitpid(pid, &status, 0). If WIFEXITED(status),
   *     return WEXITSTATUS(status). Otherwise return -1. */
  (void)argv;
  return -1;
}
