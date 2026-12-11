// s2cc's behavior, not C's: f falls off its end, and using its value is
// undefined in C. s2cc's code returns 0 there (li a0, 0 before the return).
int f(int x) { if (x) return 5; }
int main(void) { return f(0) + 10; }
