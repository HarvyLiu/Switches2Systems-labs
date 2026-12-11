// -INT_MIN wraps around to INT_MIN on RV32, so this is 1 for s2cc's code.
// gcc -O0 assumes no overflow and gives 0.
int main(void) { int m = -2147483647 - 1; return -m == m; }
