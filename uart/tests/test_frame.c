/*
 * tests/test_frame.c: tests frame.c on your own computer (not on the
 * board), built with the sanitizers. make test runs it.
 * Each check prints PASS or FAIL; the exit status is the number of FAILs.
 */
#include <stdio.h>
#include "../frame.h"

static int failed;

static void check(int ok, const char *topic, const char *what) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, what);
  if (!ok) failed++;
}

/* The 10 frame bits as text, first bit sent on the left. */
static void bits_text(uint16_t f, char out[11]) {
  for (int i = 0; i < 10; i++) out[i] = (char)('0' + ((f >> i) & 1u));
  out[10] = '\0';
}

/* The frame the tests expect: start 0, data least significant first, stop 1. */
static uint16_t want_frame(uint8_t b) {
  return (uint16_t)(0x200u | ((uint32_t)b << 1));
}

/* frame_bits(b) against the expected frame, with a hint for a wrong one. */
static void check_frame(uint8_t b, const char *name) {
  char msg[240], got[11], want[11];
  uint16_t f = frame_bits(b), w = want_frame(b);
  bits_text(f, got);
  bits_text(w, want);
  if (f == w) {
    snprintf(msg, sizeof msg, "frame_bits(%s) is %s (first bit sent on the left)", name, want);
  } else if (f >> 10) {
    snprintf(msg, sizeof msg, "frame_bits(%s) is 0x%04X: only bits 0-9 may be set (a frame has 10 bits)", name, f);
  } else {
    const char *hint = "";
    if (f == 0) hint = ": no bit is set, but the stop bit (bit 9) is always 1";
    else if (f & 1u) hint = ": the start bit (bit 0) must be 0";
    else if (!(f & 0x200u)) hint = ": the stop bit (bit 9) must be 1";
    else {
      uint8_t data = (uint8_t)(f >> 1), rev = 0;
      for (int i = 0; i < 8; i++) rev |= (uint8_t)(((b >> i) & 1u) << (7 - i));
      if (data == rev) hint = ": the data bits are backwards: the least significant bit goes first";
      else hint = ": bits 1-8 must hold the byte's bits 0-7";
    }
    snprintf(msg, sizeof msg, "frame_bits(%s) is %s, not %s (first bit sent on the left)%s", name, got, want, hint);
  }
  check(f == w, "frame", msg);
}

static void check_divisor(uint32_t baud, uint16_t want) {
  char msg[200];
  uint16_t got = divisor_for(baud);
  if (got == want) snprintf(msg, sizeof msg, "divisor_for(%u) is %u", baud, want);
  else snprintf(msg, sizeof msg, "divisor_for(%u) is %u, not %u (1843200 / (16 x %u))", baud, got, want, baud);
  check(got == want, "divisor", msg);
}

int main(void) {
  /* Step 1: frame_bits() */
  check_frame('E', "'E'");
  check_frame(0x00, "0x00");
  check_frame(0xFF, "0xFF");
  check_frame('U', "'U'");
  {
    int bad = -1;
    for (int b = 0; b < 256 && bad < 0; b++) if (frame_bits((uint8_t)b) != want_frame((uint8_t)b)) bad = b;
    char msg[200];
    if (bad < 0) snprintf(msg, sizeof msg, "all 256 bytes give the right frame");
    else {
      char got[11], want[11];
      bits_text(frame_bits((uint8_t)bad), got);
      bits_text(want_frame((uint8_t)bad), want);
      snprintf(msg, sizeof msg, "of all 256 bytes, the first with a wrong frame is 0x%02X: frame_bits(0x%02X) is %s, not %s", bad, bad, got, want);
    }
    check(bad < 0, "frame", msg);
  }

  /* Step 2: divisor_for() */
  check_divisor(115200, 1);
  check_divisor(57600, 2);
  check_divisor(38400, 3);
  check_divisor(9600, 12);
  return failed;
}
