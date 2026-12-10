int putchar(int c);

int print(int n) {
    if (n >= 10) print(n / 10);
    putchar(48 + n % 10);
    return 0;
}

int main(void) {
    print(1234);
    putchar(10);
    return 0;
}
