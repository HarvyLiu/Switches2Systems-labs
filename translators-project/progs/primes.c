/* primes.c: prints the primes below 60, then returns how many there are. */
int putchar(int c);

int print_number(int n) {
  if (n >= 10) print_number(n / 10);
  putchar(48 + n % 10);
  return 0;
}

int is_prime(int n) {
  if (n < 2) return 0;
  for (int d = 2; d * d <= n; d = d + 1)
    if (n % d == 0) return 0;
  return 1;
}

int main(void) {
  int count = 0;
  for (int n = 2; n < 60; n = n + 1) {
    if (!is_prime(n)) continue;
    print_number(n);
    putchar(32);
    count = count + 1;
  }
  putchar(10);
  return count;
}
