// The left operand first, with output: prints AB, then returns 65 - 66.
int putchar(int c);
int p(int c) { putchar(c); return c; }
int main(void) { int r = p(65) - p(66); putchar(10); return r; }
