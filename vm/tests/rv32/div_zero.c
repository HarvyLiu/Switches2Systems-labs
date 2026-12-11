// RV32 divides by zero and goes on: x / 0 is -1.
int main(void) { int z = 0; return 7 / z; }
