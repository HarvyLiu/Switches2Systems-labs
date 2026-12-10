/*
 * mysh.c: your own shell (Project: Your Own Shell).
 *
 * The loop in main is written for you: print the prompt, read one line,
 * hand it to run_line, and stop at end of file. You write split_words and
 * run_line, one checkpoint at a time. `make test` says which checks pass.
 *
 * What the finished shell does (and the checker tests):
 *   1. run:      words are split on spaces and tabs; the first word is the
 *                program, found through PATH (execvp); an unknown program
 *                prints "mysh: NAME: command not found" on stderr;
 *                the built-in `exit` ends the shell
 *   2. cd:       the built-in `cd DIR` changes the shell's own directory;
 *                `cd` alone goes to $HOME; a failure prints
 *                "mysh: cd: DIR: <reason>" on stderr
 *   3. redirect: `cmd ... > FILE` sends cmd's stdout (not stderr) to FILE,
 *                which is created or emptied
 *   4. pipe:     `a ... | b ...` (one pipe), and `> FILE` may end b
 *   5. Ctrl-C:   Ctrl-C kills the program that is running, not the shell;
 *                a program killed by a signal makes the shell print
 *                "[killed by signal N]"
 * The words `|` and `>` must have spaces around them: `ls|wc` is one word.
 */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_WORDS 64

/*
 * Split line into words, in place: put a '\0' after each word and store a
 * pointer to its first character in words[0], words[1], ... A space, a tab
 * or a '\n' ends a word, and several in a row count as one. After the last
 * word, store NULL (execvp needs it). Return the number of words, or -1 if
 * there are more than max - 1 of them.
 */
int split_words(char *line, char *words[], int max)
{
    /* Checkpoint 1: write this. */
    (void)line;
    (void)max;
    words[0] = NULL;
    return 0;
}

/*
 * Run one command line. It may change, because split_words writes into it.
 */
void run_line(char *line)
{
    /* Checkpoints 1 to 5: write this. Start with split_words, fork,
     * execvp and waitpid. */
    (void)line;
    fprintf(stderr, "mysh: run_line is not written yet\n");
}

int main(void)
{
    char *line = NULL;
    size_t cap = 0;

    for (;;) {
        printf("mysh> ");
        fflush(stdout); /* before reading, and before any fork */
        if (getline(&line, &cap, stdin) < 0)
            break; /* end of file: Ctrl-D, or the end of a file of commands */
        run_line(line);
    }
    free(line);
    return 0;
}
