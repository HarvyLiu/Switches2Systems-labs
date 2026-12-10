/* rows.c: sum a picture row by row, under cachegrind's eye.
 *
 * The picture is N x N uint32_t values, stored row by row. sum_rows walks
 * along each row, so it reads the addresses in order.
 *
 * cachegrind measures only the part between START and STOP, so the counts
 * it prints are the sum loop's, not those of filling the picture or of
 * printf. Build with make; see the chapter for the cachegrind command.
 */
#include <stdint.h>
#include <stdio.h>
#include <valgrind/cachegrind.h>

#ifndef N
#define N 1024
#endif

static uint32_t a[N][N];

/* noinline keeps the loop in its own function, as the chapter shows it. */
__attribute__((noinline)) static uint32_t sum_rows(void) {
  uint32_t sum = 0;
  for (int i = 0; i < N; i++)        /* each row */
    for (int j = 0; j < N; j++)      /* along the row */
      sum += a[i][j];
  return sum;
}

int main(void) {
  for (int i = 0; i < N; i++)
    for (int j = 0; j < N; j++)
      a[i][j] = (uint32_t)(i + j);

  CACHEGRIND_START_INSTRUMENTATION;
  uint32_t sum = sum_rows();
  CACHEGRIND_STOP_INSTRUMENTATION;

  printf("N = %d, sum = %u\n", N, sum);
  return 0;
}
