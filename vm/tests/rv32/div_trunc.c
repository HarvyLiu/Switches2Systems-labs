// / and % round toward zero, for RV32 and for C: -7 / 2 is -3, -7 % 2 is -1.
int main(void) { int a = -7; int b = 2; return (a / b) * 10 + a % b + 100; }
