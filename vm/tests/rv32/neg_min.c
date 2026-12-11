// -INT_MIN wraps around to INT_MIN on RV32, so this is 1 for s2cc's code.
// C leaves the overflow undefined, so C itself gives no answer here.
int main(void) { int m = -2147483647 - 1; return -m == m; }
