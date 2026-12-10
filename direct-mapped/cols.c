/* cols.c: sum a picture column by column, under cachegrind's eye.
 *
 * The same picture as rows.c, N x N uint32_t values stored row by row.
 * sum_cols swaps the two loops: it walks down each column, so each read is
 * N * 4 bytes after the one before.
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
__attribute__((noinline)) static uint32_t sum_cols(void) {
  uint32_t sum = 0;
  for (int j = 0; j < N; j++)        /* each column */
    for (int i = 0; i < N; i++)      /* down the column */
      sum += a[i][j];
  return sum;
}

int main(void) {
  for (int i = 0; i < N; i++)
    for (int j = 0; j < N; j++)
      a[i][j] = (uint32_t)(i + j);

  CACHEGRIND_START_INSTRUMENTATION;
  uint32_t sum = sum_cols();
  CACHEGRIND_STOP_INSTRUMENTATION;

  printf("N = %d, sum = %u\n", N, sum);
  return 0;
}
