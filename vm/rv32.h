/*
 * rv32.h: the arithmetic of s2cc's code on the course's RV32 machine,
 * done in C without undefined behavior. walk.c and vm.c both use it, so
 * s2walk and s2vm give what s2cc's code gives on your emulator, not what
 * the host's C would.
 *
 * TODO walk-expr: write the six functions below. You have written these
 * rules once already, in your emulator's exec.c (../emu/exec.c: the cases
 * for ADD, SUB, MUL, DIV and REM, and emu-alu's "compute on uint32_t";
 * emu-memory's table for division by zero and INT_MIN / -1). Here they
 * work on int32_t values instead of registers. check-walk's tests/rv32
 * programs try the corner cases.
 */
#ifndef RV32_H
#define RV32_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Stop with a message: this function is not written yet. Delete it once
   the six functions are written. */
static inline int32_t rv32_todo(const char *what)
{
    fprintf(stderr, "TODO walk-expr: %s in rv32.h is not written yet\n", what);
    exit(4);
}

/* a + b, wrapping around in 32 bits */
static inline int32_t rv_add(int32_t a, int32_t b)
{
    (void)a, (void)b;
    return rv32_todo("rv_add");
}

/* a - b, wrapping around */
static inline int32_t rv_sub(int32_t a, int32_t b)
{
    (void)a, (void)b;
    return rv32_todo("rv_sub");
}

/* a * b: the low 32 bits of the product */
static inline int32_t rv_mul(int32_t a, int32_t b)
{
    (void)a, (void)b;
    return rv32_todo("rv_mul");
}

/* -a, wrapping around (-INT_MIN is INT_MIN) */
static inline int32_t rv_neg(int32_t a)
{
    (void)a;
    return rv32_todo("rv_neg");
}

/* a / b, as RV32's div: rounded toward zero; and for the two cases where
   C's / is undefined, what the machine gives */
static inline int32_t rv_div(int32_t a, int32_t b)
{
    (void)a, (void)b;
    return rv32_todo("rv_div");
}

/* a % b, as RV32's rem */
static inline int32_t rv_rem(int32_t a, int32_t b)
{
    (void)a, (void)b;
    return rv32_todo("rv_rem");
}

#endif
