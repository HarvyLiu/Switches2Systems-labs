/*
 * tests/test_pwm.c: tests pwm_math.c on your own computer (not on the
 * chip), built with the sanitizers. make test runs it.
 *
 * One line per function: PASS when every case gives the wanted value,
 * otherwise FAIL with the first case that did not. The exit status is the
 * number of FAILs.
 */
#include <stdio.h>
#include "../pwm_math.h"

static int failed;

static void check(int ok, const char *topic, const char *what) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, what);
  if (!ok) failed++;
}

/* ------------------------------------------------ checkpoint 1 */

static void test_div_field(void) {
  static const struct { uint32_t clk, hz, bits, want; const char *why; } c[] = {
    { 40000000u, 1000u, 10u, 10000u, "40 MHz x 256 / (1000 x 2^10)" },
    { 40000000u, 1000u, 14u, 625u, "1 kHz with 14 bits: A 2, B 113" },
    { 40000000u, 5000u, 10u, 2000u, "5 kHz with 10 bits: A 7, B 208" },
    { 40000000u, 50u, 10u, 200000u, "50 Hz with 10 bits: A 781, B 64" },
    { 80000000u, 1000u, 10u, 20000u, "the 80 MHz APB clock: twice the field" },
    { 40000000u, 7000u, 10u, 1428u, "1428.57..., rounded down" },
    { 40000000u, 39062u, 10u, 256u, "A 1, B 0: the smallest field" },
    { 40000000u, 39063u, 10u, 0u, "255.99...: A would be 0, a divider below 1" },
    { 40000000u, 39u, 10u, 256410u, "A 1001: fits" },
    { 40000000u, 38u, 10u, 0u, "263157: A would be 1027, more than 10 bits" },
    { 1048572000u, 1000u, 10u, 0x3FFFFu, "0x3FFFF, the largest field: A 1023, B 255" },
    { 1048576000u, 1000u, 10u, 0u, "0x40000: A would be 1024" },
    { 40000000u, 30u, 10u, 0u, "30 Hz with 10 bits: A would be 1302" },
    { 40000000u, 10000u, 14u, 0u, "10 kHz with 14 bits: 62.5, A would be 0" },
    { 40000000u, 1000u, 15u, 0u, "15 bits: the counter has 14" },
    { 40000000u, 1000u, 0u, 0u, "0 bits" },
    { 40000000u, 0u, 10u, 0u, "0 Hz" },
  };
  char msg[256];
  for (unsigned i = 0; i < sizeof c / sizeof c[0]; i++) {
    uint32_t got = ledc_div_field(c[i].clk, c[i].hz, c[i].bits);
    if (got != c[i].want) {
      snprintf(msg, sizeof msg, "ledc_div_field(%u, %u, %u) gave %u, want %u (%s; checkpoint 1)",
               c[i].clk, c[i].hz, c[i].bits, got, c[i].want, c[i].why);
      check(0, "ledc_div_field", msg);
      return;
    }
  }
  check(1, "ledc_div_field", "10000 for 1 kHz at 10 bits from 40 MHz, rounded down, 0 when A is not 1..1023");
}

/* ------------------------------------------------ checkpoint 2 */

static void test_duty_ticks(void) {
  static const struct { uint32_t pm, bits, want; const char *why; } c[] = {
    { 250u, 10u, 256u, "25 % of 1024" },
    { 750u, 10u, 768u, "75 % of 1024" },
    { 1000u, 10u, 1024u, "100 %: 2^bits, high for the whole period" },
    { 0u, 10u, 0u, "0 %" },
    { 300u, 10u, 307u, "307.2, rounded down" },
    { 999u, 10u, 1022u, "1022.976, rounded down" },
    { 1u, 10u, 1u, "1.024, rounded down" },
    { 500u, 14u, 8192u, "50 % of 16384" },
    { 1000u, 14u, 16384u, "100 % with 14 bits" },
    { 1500u, 10u, 1024u, "over 1000 counts as 1000" },
    { 500u, 15u, 0u, "15 bits" },
    { 500u, 0u, 0u, "0 bits" },
  };
  char msg[256];
  for (unsigned i = 0; i < sizeof c / sizeof c[0]; i++) {
    uint32_t got = ledc_duty_ticks(c[i].pm, c[i].bits);
    if (got != c[i].want) {
      snprintf(msg, sizeof msg, "ledc_duty_ticks(%u, %u) gave %u, want %u (%s; checkpoint 2)",
               c[i].pm, c[i].bits, got, c[i].want, c[i].why);
      check(0, "ledc_duty_ticks", msg);
      return;
    }
  }
  check(1, "ledc_duty_ticks", "per mille x 2^bits / 1000, rounded down");
}

/* ------------------------------------------------ checkpoint 3 */

static void test_timer_conf(void) {
  static const struct { uint32_t field, bits, want; } t[] = {
    { 10000u, 10u, 0x0002710Au },
    { 625u, 14u, 0x0000271Eu },
    { 200000u, 10u, 0x0030D40Au },
    { 256u, 1u, 0x00001001u },
    { 0x3FFFFu, 14u, 0x003FFFFEu },
  };
  char msg[256];
  for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) {
    uint32_t got = ledc_timer_conf(t[i].field, t[i].bits);
    if (got != t[i].want) {
      snprintf(msg, sizeof msg, "ledc_timer_conf(%u, %u) gave 0x%08x, want 0x%08x (checkpoint 3: the field in bits 21:4, the resolution in bits 3:0)",
               t[i].field, t[i].bits, got, t[i].want);
      check(0, "ledc_timer_conf", msg);
      return;
    }
  }
  check(1, "ledc_timer_conf", "the divider field in bits 21:4, the resolution in bits 3:0");
}

static void test_duty_reg(void) {
  char msg[256];
  static const struct { uint32_t ticks, want; } d[] = {
    { 256u, 0x1000u }, { 768u, 0x3000u }, { 1024u, 0x4000u }, { 1u, 0x10u }, { 0u, 0u }, { 16384u, 0x40000u },
  };
  for (unsigned i = 0; i < sizeof d / sizeof d[0]; i++) {
    uint32_t got = ledc_duty_reg(d[i].ticks);
    if (got != d[i].want) {
      snprintf(msg, sizeof msg, "ledc_duty_reg(%u) gave 0x%08x, want 0x%08x (checkpoint 3: the ticks in bits 18:4)",
               d[i].ticks, got, d[i].want);
      check(0, "ledc_duty_reg", msg);
      return;
    }
  }
  check(1, "ledc_duty_reg", "the duty in ticks in bits 18:4");
}

/* ------------------------------------------------ checkpoint 4 */

static void test_fade(void) {
  char msg[256];
  /* step 128, 10 bits: 8 steps up, 8 down, 16 in all */
  static const uint32_t up128[16] = { 0, 128, 256, 384, 512, 640, 768, 896, 1024, 896, 768, 640, 512, 384, 256, 128 };
  for (uint32_t k = 0; k < 48; k++) {
    uint32_t got = fade_step(k, 128u, 10u);
    if (got != up128[k % 16]) {
      snprintf(msg, sizeof msg, "fade_step(%u, 128, 10) gave %u, want %u (checkpoint 4: 0, 128 ... 1024 ... 128, then again from 0)",
               k, got, up128[k % 16]);
      check(0, "fade_step", msg);
      return;
    }
  }
  static const struct { uint32_t k, step, bits, want; const char *why; } c[] = {
    { 16u, 64u, 10u, 1024u, "step 64: the top after 16 steps" },
    { 17u, 64u, 10u, 960u, "step 64: on the way down" },
    { 31u, 64u, 10u, 64u, "step 64: the last step of a fade" },
    { 32u, 64u, 10u, 0u, "step 64: a fade is 32 steps, then 0 again" },
    { 0xFFFFFFFFu, 64u, 10u, 64u, "k = 0xFFFFFFFF is step 31 of its fade" },
    { 0xFFFFFFFFu, 128u, 10u, 128u, "k = 0xFFFFFFFF is step 15 of its fade" },
    { 3u, 4096u, 14u, 12288u, "14 bits, step 4096: 0, 4096, 8192, 12288, 16384" },
    { 5u, 4096u, 14u, 12288u, "14 bits, step 4096: on the way down" },
    { 1u, 1024u, 10u, 1024u, "one step up, one step down" },
    { 2u, 1024u, 10u, 0u, "one step up, one step down" },
    { 5u, 0u, 10u, 0u, "step 0" },
  };
  for (unsigned i = 0; i < sizeof c / sizeof c[0]; i++) {
    uint32_t got = fade_step(c[i].k, c[i].step, c[i].bits);
    if (got != c[i].want) {
      snprintf(msg, sizeof msg, "fade_step(%u, %u, %u) gave %u, want %u (%s; checkpoint 4)",
               c[i].k, c[i].step, c[i].bits, got, c[i].want, c[i].why);
      check(0, "fade_step", msg);
      return;
    }
  }
  check(1, "fade_step", "up from 0 to 2^bits and back down, then again, for any k");
}

int main(void) {
  test_div_field();
  test_duty_ticks();
  test_timer_conf();
  test_duty_reg();
  test_fade();
  return failed;
}
