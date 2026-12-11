// RV32: INT_MIN / -1 is INT_MIN and INT_MIN % -1 is 0 (both undefined in C).
int main(void) { int m = -2147483647 - 1; int n = -1; return (m / n == m) + 2 * (m % n == 0); }
