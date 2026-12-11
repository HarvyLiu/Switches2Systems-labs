/* loops.c: two nested loops and arithmetic, no calls inside the loops.
   Prints the sum; the exit status is its low 8 bits. */
int putchar(int c);

int print_number(int n) {
    if (n >= 10) print_number(n / 10);
    putchar(48 + n % 10);
    return 0;
}

int main(void) {
    int s = 0;
    for (int i = 0; i < 300; i = i + 1)
        for (int j = 0; j < 1000; j = j + 1)
            s = (s + i * j + 7) % 1000003;
    print_number(s);
    putchar(10);
    return s;
}
