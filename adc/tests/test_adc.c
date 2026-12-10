/*
 * tests/test_adc.c: tests adcmath.c on your own computer (not on the chip),
 * built with the sanitizers. make test runs it.
 *
 * Each function gets a list of cases; the first case that comes out wrong
 * is printed. Each check prints PASS or FAIL; the exit status is the number
 * of FAILs.
 */
#include <stdio.h>
#include "../adcmath.h"

static int failed;

static void check(int ok, const char *topic, const char *what) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, what);
  if (!ok) failed++;
}

struct case3 { uint32_t a, b, c, want; };

/* ------------------------------------------------ checkpoint 1 */

static void check_code_to_mv(void) {
  static const struct case3 cases[] = {
    { 2050, 3300, 0, 1652 }, { 1025, 3300, 0, 826 }, { 4095, 3300, 0, 3300 },
    { 0, 3300, 0, 0 },       { 1, 3300, 0, 1 },      { 3074, 3300, 0, 2477 },
    { 2048, 3300, 0, 1650 }, { 4095, 1100, 0, 1100 }, { 3, 1100, 0, 1 },
    { 1, 1100, 0, 0 },
  };
  for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
    uint32_t got = adc_code_to_mv(cases[i].a, cases[i].b);
    if (got != cases[i].want) {
      char msg[200];
      snprintf(msg, sizeof msg, "adc_code_to_mv(%u, %u) gave %u, want %u (checkpoint 1: code * full_mv / 4095, to the nearest mV)",
               (unsigned)cases[i].a, (unsigned)cases[i].b, (unsigned)got, (unsigned)cases[i].want);
      check(0, "adc_code_to_mv", msg);
      return;
    }
  }
  check(1, "adc_code_to_mv", "2050 -> 1652, 1025 -> 826, 4095 -> 3300 and 1 -> 1 mV at 3300 mV full scale");
}

/* ------------------------------------------------ checkpoint 2 */

static void check_divider(void) {
  static const struct case3 cases[] = {
    { 3300, 10000, 10000, 1650 }, { 3300, 7500, 2500, 825 }, { 3300, 2200, 1000, 1031 },
    { 3300, 1000, 2200, 2269 },   { 3300, 4700, 10000, 2245 }, { 3300, 0, 1000, 3300 },
    { 3300, 1000, 0, 0 },
  };
  for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
    uint32_t got = divider_mv(cases[i].a, cases[i].b, cases[i].c);
    if (got != cases[i].want) {
      char msg[220];
      snprintf(msg, sizeof msg, "divider_mv(%u, %u, %u) gave %u, want %u (checkpoint 2: vin_mv * r2 / (r1 + r2), to the nearest mV)",
               (unsigned)cases[i].a, (unsigned)cases[i].b, (unsigned)cases[i].c, (unsigned)got, (unsigned)cases[i].want);
      check(0, "divider_mv", msg);
      return;
    }
  }
  check(1, "divider_mv", "10k over 10k gives 1650 mV, 7.5k over 2.5k 825 mV, 2.2k over 1k 1031 mV");
}

/* ------------------------------------------------ checkpoint 3 */

static void check_mv_to_code(void) {
  static const struct case3 cases[] = {
    { 1650, 3300, 0, 2048 }, { 826, 3300, 0, 1025 },  { 1652, 3300, 0, 2050 },
    { 0, 3300, 0, 0 },       { 3299, 3300, 0, 4094 }, { 3300, 3300, 0, 4095 },
    { 5000, 3300, 0, 4095 }, { 550, 1100, 0, 2048 },
  };
  for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
    uint32_t got = adc_mv_to_code(cases[i].a, cases[i].b);
    if (got != cases[i].want) {
      char msg[220];
      snprintf(msg, sizeof msg, "adc_mv_to_code(%u, %u) gave %u, want %u (checkpoint 3: mv * 4095 / full_mv, to the nearest code; full_mv and above give 4095)",
               (unsigned)cases[i].a, (unsigned)cases[i].b, (unsigned)got, (unsigned)cases[i].want);
      check(0, "adc_mv_to_code", msg);
      return;
    }
  }
  check(1, "adc_mv_to_code", "1650 mV -> 2048, 826 mV -> 1025, and 5000 mV stops at 4095");
}

/* ------------------------------------------------ checkpoint 4 */

static void check_onetime(void) {
  static const struct case3 cases[] = {
    { 0, 3, 0, 0x81800000u }, { 0, 0, 0, 0x80000000u }, { 4, 0, 0, 0x88000000u },
    { 2, 2, 0, 0x85000000u }, { 1, 1, 0, 0x82800000u },
  };
  for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
    uint32_t got = adc_onetime(cases[i].a, cases[i].b);
    if (got != cases[i].want) {
      char msg[220];
      snprintf(msg, sizeof msg, "adc_onetime(%u, %u) gave 0x%08x, want 0x%08x (checkpoint 4: bit 31 ADC1, channel in 28:25, atten in 24:23, START 0)",
               (unsigned)cases[i].a, (unsigned)cases[i].b, (unsigned)got, (unsigned)cases[i].want);
      check(0, "adc_onetime", msg);
      return;
    }
  }
  check(1, "adc_onetime", "channel 0 at atten 3 is 0x81800000, channel 4 at atten 0 is 0x88000000");
}

/* ------------------------------------------------ checkpoint 5 */

static void check_average(void) {
  static const uint16_t one_two[] = { 1, 2 };
  static const uint16_t three[] = { 1, 2, 2 };
  static const uint16_t low[] = { 0, 0, 0, 1 };
  static const uint16_t near[] = { 1025, 1026, 1025, 1026 };
  static const uint16_t seven[] = { 7 };
  static uint16_t full[32];
  for (int i = 0; i < 32; i++) full[i] = 4095;
  static const struct { const uint16_t *v; uint32_t n, want; const char *name; } cases[] = {
    { one_two, 2, 2, "{1, 2}" },        { three, 3, 2, "{1, 2, 2}" },
    { low, 4, 0, "{0, 0, 0, 1}" },      { near, 4, 1026, "{1025, 1026, 1025, 1026}" },
    { seven, 1, 7, "{7}" },             { full, 32, 4095, "32 codes of 4095" },
    { one_two, 0, 0, "no codes (n 0)" },
  };
  for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
    uint32_t got = adc_average(cases[i].v, cases[i].n);
    if (got != cases[i].want) {
      char msg[220];
      snprintf(msg, sizeof msg, "adc_average of %s gave %u, want %u (checkpoint 5: add them all up, then divide by n, to the nearest code)",
               cases[i].name, (unsigned)got, (unsigned)cases[i].want);
      check(0, "adc_average", msg);
      return;
    }
  }
  check(1, "adc_average", "{1, 2} averages to 2, {0, 0, 0, 1} to 0, and 32 codes of 4095 to 4095");
}

int main(void) {
  check_code_to_mv();
  check_divider();
  check_mv_to_code();
  check_onetime();
  check_average();
  return failed;
}
