/*
 * main.c (given): s2as's command line and its passes.
 *
 *   ./s2as -t PROG.s         the tokens of every line, then stop
 *   ./s2as -s PROG.s         pass 1 and pass 2's label check, then the
 *                            symbol table
 *   ./s2as PROG.s [OUT]      pass 1 and pass 2, then OUT.text.bin and
 *                            OUT.data.bin. Without OUT, the files go in
 *                            the current folder, named after PROG.s:
 *                            ./s2as tests/progs/sort.s writes
 *                            sort.text.bin and sort.data.bin here, never
 *                            next to the test's own expected files
 *
 * Each pass reads the file from the start, one line at a time, as you did
 * on paper: open it, read_line until the end, close it. Pass 2 runs only
 * if pass 1 found no error, and the image files are written only if
 * neither pass found one.
 *
 * Exit status: 0; 1 if the program has an error (the messages are on
 * stderr, and no image file is written); 2 if a file cannot be read or
 * written (then no image file is left behind either), or the command
 * line is wrong.
 */
#include <stdlib.h>
#include <string.h>
#include "s2as.h"

enum { PASS_TOKENS, PASS_1, PASS_2 };

/* The -t format: "LINE: KIND(text) KIND(text) ...", and a NUM token also
   shows its value: NUM(0x10)=16. Lines without tokens print nothing. */
static void print_tokens(const struct line *ln)
{
    if (ln->ntok == 0)
        return;
    printf("%d:", ln->num);
    for (int i = 0; i < ln->ntok; i++) {
        const struct token *t = &ln->tok[i];
        printf(" %s(%s)", kind_name(t->kind), t->text);
        if (t->kind == T_NUM)
            printf("=%lld", (long long)t->value);
    }
    printf("\n");
}

/* Read the whole file once, handing each line to the pass. */
static void run_pass(int pass, int write)
{
    FILE *f = fopen(src_name, "r");
    if (f == NULL) {
        perror(src_name);
        exit(2);
    }
    struct line ln;
    int num = 0;
    if (pass != PASS_TOKENS)
        start_pass();
    while (read_line(f, &num, &ln)) {
        if (pass == PASS_TOKENS)
            print_tokens(&ln);
        else if (pass == PASS_1)
            count_line(&ln, 1);
        else
            pass2_line(&ln, write);
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    int i = 1, tokens = 0, symbols = 0;
    if (i < argc && strcmp(argv[i], "-t") == 0) { tokens = 1; i++; }
    else if (i < argc && strcmp(argv[i], "-s") == 0) { symbols = 1; i++; }
    if (i >= argc || argc - i > ((tokens || symbols) ? 1 : 2)) {
        fprintf(stderr, "usage: %s [-t | -s] PROG.s\n       %s PROG.s [OUT]\n", argv[0], argv[0]);
        return 2;
    }
    src_name = argv[i];

    char out[1024];
    if (i + 1 < argc) {
        snprintf(out, sizeof out, "%s", argv[i + 1]);
    } else {
        const char *base = strrchr(src_name, '/');   /* the name without its folder */
        snprintf(out, sizeof out, "%s", base != NULL ? base + 1 : src_name);
        size_t n = strlen(out);
        if (n > 2 && strcmp(out + n - 2, ".s") == 0)
            out[n - 2] = '\0';
    }

    if (tokens) {
        run_pass(PASS_TOKENS, 0);
        return errors ? 1 : 0;
    }
    run_pass(PASS_1, 0);
    if (errors)
        return 1;
    run_pass(PASS_2, !symbols);
    if (errors)
        return 1;
    if (symbols) {
        print_symbols();
        return 0;
    }
    return write_image(out) == 0 ? 0 : 2;
}
