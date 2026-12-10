#ifndef PIPELINE_H
#define PIPELINE_H

/* Run  left | right : the standard output of the program left[0] goes into
 * a pipe, and the program right[0] reads the pipe as its standard input.
 * left and right are argv arrays that end with NULL, as execvp wants.
 *
 * Waits for both programs. Returns the exit status of right (as a shell
 * does), or -1 if pipe or fork failed. */
int pipeline(char *left[], char *right[]);

#endif
