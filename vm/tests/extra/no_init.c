// s2cc's behavior, not C's: x has no value, so reading it is undefined in C.
// s2cc gives x a stack slot and leaves it alone, so it keeps 5 from the
// first pass of the loop: 5 + 5 + 5.
int main(void) { int s = 0; int i = 0; while (i < 3) { int x; if (i == 0) x = 5; s = s + x; i = i + 1; } return s; }
