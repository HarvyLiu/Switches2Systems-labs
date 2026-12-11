// The arguments left to right, as s2cc evaluates them: prints AB.
int putchar(int c);
int p(int c) { putchar(c); return c; }
int two(int a, int b) { return a - b; }
int main(void) { int r = two(p(65), p(66)); putchar(10); return r; }
