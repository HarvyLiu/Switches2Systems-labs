// - wraps around: INT_MIN - 1 is INT_MAX; its top byte is 127.
int main(void) { int x = -2147483647 - 1; x = x - 1; return x / 16777216; }
