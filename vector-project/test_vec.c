/* test_vec: checks the Vec library, one test per checkpoint. Prints "ok  name"
 * for each test that passes. The first check that fails prints one line that
 * starts with FAIL and stops the program with status 1.
 *
 * make test builds this with AddressSanitizer and UBSan, so a memory error
 * (and, at the end, a leak) stops it with a report. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "vec.h"

#define CHECK(cond, ...)             \
  do {                               \
    if (!(cond)) {                   \
      printf("FAIL  " __VA_ARGS__);  \
      printf("\n");                  \
      exit(1);                       \
    }                                \
  } while (0)

static void test_new_free(void) {
  Vec *v = vec_new();
  CHECK(v != NULL, "new: vec_new returned NULL");
  CHECK(v->len == 0, "new: len is %zu, want 0", v->len);
  CHECK(v->cap == 0, "new: cap is %zu, want 0", v->cap);
  CHECK(v->data == NULL, "new: data should be NULL until the first push");
  vec_free(v);
  vec_free(NULL);
  printf("ok  new and free\n");
}

static void test_push_few(void) {
  Vec *v = vec_new();
  CHECK(v != NULL, "push: vec_new returned NULL");
  for (int i = 1; i <= 3; i++) CHECK(vec_push(v, i * 10) == 0, "push: vec_push(%d) failed", i * 10);
  CHECK(v->len == 3, "push: len is %zu after 3 pushes, want 3", v->len);
  CHECK(v->cap == 8, "push: cap is %zu after 3 pushes, want 8", v->cap);
  CHECK(v->data != NULL && v->data[0] == 10 && v->data[1] == 20 && v->data[2] == 30, "push: the items are not 10, 20, 30");
  vec_free(v);
  printf("ok  push\n");
}

static void test_growth(void) {
  Vec *v = vec_new();
  CHECK(v != NULL, "growth: vec_new returned NULL");
  size_t want_cap = 0;
  for (int i = 0; i < 100; i++) {
    if ((size_t)i == want_cap) want_cap = want_cap < 8 ? 8 : want_cap * 2;
    CHECK(vec_push(v, i * i) == 0, "growth: vec_push #%d failed", i + 1);
    CHECK(v->len == (size_t)i + 1, "growth: len is %zu after push #%d", v->len, i + 1);
    CHECK(v->cap == want_cap, "growth: cap is %zu after push #%d, want %zu", v->cap, i + 1, want_cap);
  }
  for (int i = 0; i < 100; i++) CHECK(v->data[i] == i * i, "growth: item %d is %d, want %d (lost in a move?)", i, v->data[i], i * i);
  vec_free(v);
  printf("ok  growth\n");
}

static void test_get(void) {
  Vec *v = vec_new();
  CHECK(v != NULL, "get: vec_new returned NULL");
  int out = -7;
  CHECK(vec_get(v, 0, &out) == -1, "get: item 0 of an empty Vec should fail");
  for (int i = 0; i < 3; i++) vec_push(v, 100 + i);
  CHECK(vec_get(v, 2, &out) == 0 && out == 102, "get: item 2 should be 102");
  out = -7;
  CHECK(vec_get(v, 3, &out) == -1, "get: item 3 of 3 should fail (cap is %zu, but len is 3)", v->cap);
  CHECK(out == -7, "get: a failed get must leave *out alone");
  CHECK(vec_get(v, 5, &out) == -1, "get: item 5 of 3 should fail");
  vec_free(v);
  printf("ok  get\n");
}

#ifdef CHALLENGE
static void test_reserve(void) {
  Vec *v = vec_new();
  CHECK(v != NULL, "reserve: vec_new returned NULL");
  vec_push(v, 5);
  CHECK(vec_reserve(v, 1000) == 0, "reserve: vec_reserve(v, 1000) failed");
  CHECK(v->cap >= 1000 && v->len == 1, "reserve: want cap >= 1000 and len 1, got cap %zu, len %zu", v->cap, v->len);
  CHECK(v->data[0] == 5, "reserve: item 0 was lost");
  size_t cap = v->cap;
  CHECK(vec_reserve(v, 10) == 0 && v->cap == cap, "reserve: asking for less must change nothing");
  CHECK(vec_reserve(v, SIZE_MAX / sizeof(int) + 1) == -1, "reserve: n * sizeof(int) overflows size_t, want -1");
  CHECK(v->cap == cap && v->data[0] == 5, "reserve: a failed reserve must leave the Vec as it was");
  vec_free(v);
  printf("ok  reserve\n");
}
#endif

int main(void) {
  test_new_free();
  test_push_few();
  test_growth();
  test_get();
#ifdef CHALLENGE
  test_reserve();
#endif
  printf("all tests passed\n");
  return 0;
}
