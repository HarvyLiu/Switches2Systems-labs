/* primes.c: how many primes are below 20000, by trial division: loops,
   %, and one call for each number. Prints the count; the exit status is
   its low 8 bits. */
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
    for (int n = 2; n < 20000; n = n + 1)
        if (is_prime(n)) count = count + 1;
    print_number(count);
    putchar(10);
    return count;
}
