/*
 * pass1.c (yours, 36.1, checkpoint 1): the two counters, the size of every
 * line, and the label check at the start of pass 2. README.md,
 * "Checkpoint 1", has the rules the tests check.
 *
 * main.c reads the file once for pass 1, calling count_line(ln, 1) for each
 * line, and once more for pass 2, where pass2_line() (pass2.c) calls
 * count_line(ln, 2) and check_labels(ln) for each line. Both passes start
 * with start_pass().
 */
#include <string.h>
#include "s2as.h"

int section;            /* SEC_TEXT or SEC_DATA: where the next line goes */
uint32_t counter[2];    /* counter[SEC_TEXT], counter[SEC_DATA]: the next address in each */

/* TODO symbols: both counters to their start address, and the section to .text. */
void start_pass(void)
{
    todo("start_pass() in pass1.c (36.1)");
}

/*
 * TODO symbols: how many words li rd, value makes: 1 or 2. Values from
 * 0x80000000 to 0xffffffff are the same 32 bits as a negative number:
 * subtract 0x100000000 first. Then: 1 if the value fits in 12 signed bits
 * (-2048 to 2047), 1 if its low 12 bits are 0, otherwise 2. Pass 1 sizes
 * li with this function and pass 2 (36.2) expands li with it.
 */
int li_words(int64_t value)
{
    (void)value;
    todo("li_words() in pass1.c (36.1)");
    return 1;
}

/* TODO symbols: the index of the first token after the labels at the start
   of the line (each label is a NAME then a COLON; there may be several). */
int skip_labels(const struct line *ln)
{
    (void)ln;
    todo("skip_labels() in pass1.c (36.1)");
    return 0;
}

/*
 * TODO symbols: one line of pass 1 (pass 1) or pass 2 (pass 2):
 *   - in pass 1 only, define each label at the current counter;
 *   - a first token after the labels that is not a NAME: error_at, add
 *     nothing (pass 1 reports it; pass 2 never runs after an error);
 *   - a directive (a name starting with '.'): call
 *     directive_size(ln, first, address) first, for every directive, so
 *     that it checks the line (.text foo is an error) and reports its own
 *     errors (it returns -1 then: add nothing); then .text and .data
 *     switch the section, and any other directive adds that size;
 *   - an instruction adds its size: 8 for la, 4 * li_words(value) for
 *     li rd, NUMBER, 4 for every other instruction (call is one jal),
 *     li rd, label included (pass 2 reports that one).
 * Pass 2 calls it too, so that the counters move exactly as in pass 1.
 */
void count_line(const struct line *ln, int pass)
{
    (void)ln;
    (void)pass;
    todo("count_line() in pass1.c (36.1)");
}

/*
 * TODO symbols: pass 2's first job. On an instruction line (not a
 * directive), every NAME after the mnemonic that is not a register
 * (parse_reg) must be a label in the table: report each one that is not
 * with error_at, and return -1. Otherwise return 0.
 */
int check_labels(const struct line *ln)
{
    (void)ln;
    todo("check_labels() in pass1.c (36.1)");
    return -1;
}
