/* runcmd.h: run one command in a child process and wait for it. */
#ifndef RUNCMD_H
#define RUNCMD_H

/* Run argv[0] with the arguments argv[0], argv[1], ... up to the NULL that
 * ends the array, in a new child process, found through PATH. Wait for the
 * child to finish. Return its exit status (0 to 255), 127 if the program
 * could not be started, or -1 if fork failed or the child did not exit
 * normally. */
int run_command(char *argv[]);

#endif
