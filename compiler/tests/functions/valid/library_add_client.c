/* gcc-compiled caller: keeps x in its frame (s0 at -O0) across the call. */
int add_mul(int a, int b, int c);

int main(void)
{
    int x = 7;
    int r = add_mul(1, 2, 3);
    return x * 10 + r;
}
