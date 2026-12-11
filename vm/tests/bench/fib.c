/* fib.c: fib(26) the slow way, by two calls each time: almost all calls.
   Prints the result; the exit status is its low 8 bits. */
int putchar(int c);

int print_number(int n) {
    if (n >= 10) print_number(n / 10);
    putchar(48 + n % 10);
    return 0;
}

int fib(int n) {
    if (n < 2) return n;
    return fib(n - 1) + fib(n - 2);
}

int main(void) {
    int r = fib(26);
    print_number(r);
    putchar(10);
    return r;
}
