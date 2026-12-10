/* gcc-compiled: main calls quad (compiled code), which calls twice_c (gcc). */
int quad(int x);

int twice_c(int x)
{
    return 2 * x;
}

int main(void)
{
    int keep = 3;
    return quad(10) + keep;
}
