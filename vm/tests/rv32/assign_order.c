// The left operand first: s2cc stores 2 into a before it reads a again.
// C does not say which operand of + comes first, so this is undefined in C.
int main(void) { int a = 1; return (a = 2) * 10 + a; }
