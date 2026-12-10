/* Compiled by gcc -O0: main keeps keep in its frame (s0) across the call
 * to fact, which s2cc compiled. */
int fact(int n);

int main(void)
{
    int keep = 7;
    return fact(5) + keep;
}
