/* collatz.c: the Collatz steps of every start from 1 to 3000, added up:
   a while loop with an if inside. Prints the total; the exit status is
   its low 8 bits. */
int putchar(int c);

int print_number(int n) {
    if (n >= 10) print_number(n / 10);
    putchar(48 + n % 10);
    return 0;
}

int main(void) {
    int total = 0;
    for (int start = 1; start <= 3000; start = start + 1) {
        int n = start;
        while (n != 1) {
            if (n % 2 == 0) n = n / 2;
            else n = 3 * n + 1;
            total = total + 1;
        }
    }
    print_number(total);
    putchar(10);
    return total;
}
