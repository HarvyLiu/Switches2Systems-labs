/* sum_to: add up 1 + 2 + ... + n, the loop you hand-compiled in Part 10. */
int sum_to(int n) {
  int total = 0;
  for (int i = 1; i <= n; i = i + 1) {
    total = total + i;
  }
  return total;
}
