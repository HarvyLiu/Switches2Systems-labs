// + wraps around in 32 bits: INT_MAX + 1 is INT_MIN; its top byte is 128.
int main(void) { int x = 2147483647; x = x + 1; return x / 16777216; }
