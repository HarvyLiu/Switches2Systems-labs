/* test_kit: a minimal test runner for the kit. Each test_ function checks
 * one function of the kit with assert, then prints "ok". main runs them in
 * order. The first assert that fails stops the whole program, naming the
 * file, the line, the test and the condition that was false. */
#include <assert.h>
#include <stdio.h>
#include "kit.h"

static void test_max2(void) {
  assert(max2(7, 3) == 7);
  assert(max2(3, 7) == 7);
  assert(max2(-2, -9) == -2);
  assert(max2(4, 4) == 4);
  printf("ok  max2\n");
}

static void test_sum_to(void) {
  assert(sum_to(0) == 0);
  assert(sum_to(1) == 1);
  assert(sum_to(10) == 55);
  printf("ok  sum_to\n");
}

static void test_fact(void) {
  assert(fact(0) == 1);
  assert(fact(1) == 1);
  assert(fact(5) == 120);
  assert(fact(12) == 479001600);
  printf("ok  fact\n");
}

static void test_count_ones(void) {
  assert(count_ones(0) == 0);
  assert(count_ones(0xB5) == 5);
  assert(count_ones(0xFFFFFFFF) == 32);
  printf("ok  count_ones\n");
}

static void test_brightest(void) {
  assert(brightest(0x336699) == 0x99);
  assert(brightest(0xFF0000) == 0xFF);
  assert(brightest(0x000000) == 0);
  printf("ok  brightest\n");
}

static void test_swap(void) {
  int x = 3;
  int y = 7;
  swap(&x, &y);
  assert(x == 7);
  assert(y == 3);
  printf("ok  swap\n");
}

static void test_span(void) {
  assert(span(3, 7) == 4);
  assert(span(7, 3) == 4);
  assert(span(-5, 2) == 7);
  printf("ok  span\n");
}

static void test_divide(void) {
  int q = 0;
  int r = -1;
  divide(30, 5, &q, NULL);
  assert(q == 6);
  assert(r == -1);
  divide(17, 5, &q, &r);
  assert(q == 3);
  assert(r == 2);
  printf("ok  divide\n");
}

int main(void) {
  test_max2();
  test_sum_to();
  test_fact();
  test_count_ones();
  test_brightest();
  test_swap();
  test_span();
  test_divide();
  printf("all tests passed\n");
  return 0;
}
