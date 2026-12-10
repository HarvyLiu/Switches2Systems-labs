/*
 * tests/test.c: calls every function in calls.s and prints one PASS or
 * FAIL line per check (do not edit). The Makefile builds it four times:
 * with CP=1, 2 or 3 it runs one checkpoint's checks (build/cp1.elf ...),
 * with CP=0 all of them (build/test.elf). main's result, the number of
 * FAIL lines, goes to the exit device through start.s.
 */
#include <stdint.h>

#include "../calls.h"
#include "../console.h"

#ifndef CP
#define CP 0
#endif

typedef void (*anyfn)(void);
uint32_t check_call(anyfn fn, uint32_t a, uint32_t b, uint32_t c, uint32_t d);
int32_t check_call9(anyfn fn);
extern uint32_t cc_bad, cc_hi, cc_misaligned;
/* The weak stand-ins of tests/harness.s, under their second names. */
void standin_sum_words(void), standin_mul_wide(void), standin_sum9(void),
  standin_sum_squares(void), standin_map_ints(void), standin_get_scale(void),
  standin_bump_count(void);
extern const uint32_t standin_asm_primes[5];
extern uint32_t square_calls;

static int failures;

static void line(int ok, const char *what) {
  put_str(ok ? "PASS  " : "FAIL  ");
  put_str(what);
  if (!ok) failures++;
}

static void got_want(uint32_t got, uint32_t want) {
  if (got != want) {
    put_str(": got ");
    put_hex(got);
    put_str(", want ");
    put_hex(want);
  }
  put_char('\n');
}

/* Is the name still the weak stand-in? Then calls.s has no global symbol
   of that name. */
static int missing(anyfn fn, anyfn standin, const char *name) {
  if (fn == standin) {
    line(0, name);
    put_str(": calls.s has no global symbol of this name (is there a .globl line?)\n");
    return 1;
  }
  return 0;
}

/* After check_call: did s0-s11 and sp come back, and the caller's frame
   stay as it was? */
static void saved(const char *what) {
  line(cc_bad == 0, what);
  if (cc_bad & 0x1fff) {
    put_str(": changed and not restored:");
    for (int i = 0; i < 12; i++)
      if ((cc_bad >> i) & 1) {
        put_str(" s");
        if (i >= 10) put_char('1');
        put_char((char)('0' + i % 10));
      }
    if ((cc_bad >> 12) & 1) put_str(" sp");
  }
  if ((cc_bad >> 13) & 1) put_str(": it stored into its caller's frame, above the sp it was given");
  put_char('\n');
}

static const uint32_t words[6] = {1, 20, 300, 4000, 50000, 600000};

static void cp1(void) {
  uint32_t r;
  if (!missing((anyfn)sum_words, standin_sum_words, "cp1: sum_words")) {
    r = check_call((anyfn)sum_words, (uint32_t)words, 6, 0, 0);
    line(r == 654321, "cp1: sum_words(words, 6)");
    got_want(r, 654321);
    saved("cp1: sum_words keeps s0-s11 and sp");
    r = check_call((anyfn)sum_words, (uint32_t)words, 0, 0, 0);
    line(r == 0, "cp1: sum_words(words, 0)");
    got_want(r, 0);
  }
  if (!missing((anyfn)mul_wide, standin_mul_wide, "cp1: mul_wide")) {
    uint64_t want = (uint64_t)0xfffffffeu * 0x10001u;
    r = check_call((anyfn)mul_wide, 0xfffffffeu, 0x10001u, 0, 0);
    line(r == (uint32_t)want, "cp1: mul_wide(0xfffffffe, 0x10001), low word in a0");
    got_want(r, (uint32_t)want);
    line(cc_hi == (uint32_t)(want >> 32), "cp1: mul_wide(0xfffffffe, 0x10001), high word in a1");
    got_want(cc_hi, (uint32_t)(want >> 32));
    saved("cp1: mul_wide keeps s0-s11 and sp");
    /* Both operands at or above 2^31: a signed multiply (mulh, or mulhsu
       either way round) gives another high word. */
    want = (uint64_t)0xffffffffu * 0xfffffffeu;
    r = check_call((anyfn)mul_wide, 0xffffffffu, 0xfffffffeu, 0, 0);
    line(r == (uint32_t)want, "cp1: mul_wide(0xffffffff, 0xfffffffe), low word in a0");
    got_want(r, (uint32_t)want);
    line(cc_hi == (uint32_t)(want >> 32), "cp1: mul_wide(0xffffffff, 0xfffffffe), high word in a1");
    got_want(cc_hi, (uint32_t)(want >> 32));
  }
  if (!missing((anyfn)sum9, standin_sum9, "cp1: sum9")) {
    int32_t s = sum9(1, 2, 4, 8, 16, 32, 64, 128, 256);
    line(s == 511, "cp1: sum9(1, 2, 4, ..., 256) called from C");
    got_want((uint32_t)s, 511);
    s = check_call9((anyfn)sum9);
    line(s == 511, "cp1: sum9 again, other words on the stack above the ninth");
    got_want((uint32_t)s, 511);
    saved("cp1: sum9 keeps s0-s11 and sp");
  }
}

static const int32_t in[5] = {3, -1, 0, 100, 7};
static int32_t out[5];

static void cp2(void) {
  uint32_t r;
  if (!missing((anyfn)sum_squares, standin_sum_squares, "cp2: sum_squares")) {
    square_calls = 0;
    cc_misaligned = 0;
    r = check_call((anyfn)sum_squares, 10, 0, 0, 0);
    line(r == 385, "cp2: sum_squares(10) calls square() in C");
    got_want(r, 385);
    line(square_calls == 10, "cp2: sum_squares(10) calls square() 10 times");
    got_want(square_calls, 10);
    saved("cp2: sum_squares keeps s0-s11 and sp");
    line(cc_misaligned == 0, "cp2: sp is a multiple of 16 when sum_squares calls C");
    got_want(cc_misaligned, 0);
    square_calls = 0;
    r = check_call((anyfn)sum_squares, 0, 0, 0, 0);
    line(r == 0 && square_calls == 0, "cp2: sum_squares(0) is 0, with no call");
    got_want(r, 0);
  }
  if (!missing((anyfn)map_ints, standin_map_ints, "cp2: map_ints")) {
    cc_misaligned = 0;
    for (int i = 0; i < 5; i++) out[i] = 0x7777;
    check_call((anyfn)map_ints, (uint32_t)negate, (uint32_t)in, (uint32_t)out, 5);
    int ok = 1;
    for (int i = 0; i < 5; i++) ok &= out[i] == -in[i];
    line(ok, "cp2: map_ints(negate, in, out, 5) through a function pointer");
    put_char('\n');
    saved("cp2: map_ints keeps s0-s11 and sp");
    line(cc_misaligned == 0, "cp2: sp is a multiple of 16 when map_ints calls C");
    got_want(cc_misaligned, 0);
    for (int i = 0; i < 5; i++) out[i] = 0x7777;
    check_call((anyfn)map_ints, (uint32_t)negate, (uint32_t)in, (uint32_t)out, 0);
    ok = 1;
    for (int i = 0; i < 5; i++) ok &= out[i] == 0x7777;
    line(ok, "cp2: map_ints(negate, in, out, 0) writes nothing");
    put_char('\n');
    /* Another f: map_ints must call the one it is given, once per element. */
    square_calls = 0;
    check_call((anyfn)map_ints, (uint32_t)square, (uint32_t)in, (uint32_t)out, 5);
    ok = square_calls == 5;
    for (int i = 0; i < 5; i++) ok &= out[i] == in[i] * in[i];
    line(ok, "cp2: map_ints(square, in, out, 5) calls the f it is given");
    if (!ok) put_str(": it did not call square once per element (does it call f with jalr?)");
    put_char('\n');
  }
}

static void cp3(void) {
  uint32_t r;
  if (!missing((anyfn)get_scale, standin_get_scale, "cp3: get_scale")) {
    r = check_call((anyfn)get_scale, 0, 0, 0, 0);
    line(r == 0x12345, "cp3: get_scale() reads C's scale");
    if (scale != 0x12345)
      put_str(": C's scale itself is not 0x12345 here (does your link.ld put .data.* in .data?)");
    got_want(r, 0x12345);
  }
  if (!missing((anyfn)bump_count, standin_bump_count, "cp3: bump_count")) {
    count = 41;
    check_call((anyfn)bump_count, 0, 0, 0, 0);
    line(count == 42, "cp3: bump_count() adds 1 to C's count");
    got_want(count, 42);
  }
  if (&asm_primes[0] == &standin_asm_primes[0]) {
    line(0, "cp3: asm_primes");
    put_str(": calls.s has no global symbol of this name (is there a .globl line?)\n");
    return;
  }
  int ok = 1;
  uint32_t sum = 0;
  static const uint32_t primes[5] = {2, 3, 5, 7, 11};
  for (int i = 0; i < 5; i++) {
    ok &= asm_primes[i] == primes[i];
    sum += asm_primes[i];
  }
  line(ok, "cp3: C reads asm_primes, defined in calls.s (2, 3, 5, 7, 11)");
  if (!ok) {
    put_str(": the sum is ");
    put_hex(sum);
    put_str(", want 0x0000001c");
  }
  put_char('\n');
}

int main(void) {
  if (CP == 0 || CP == 1) cp1();
  if (CP == 0 || CP == 2) cp2();
  if (CP == 0 || CP == 3) cp3();
  put_str("-- end of the checks\n");
  return failures;
}
