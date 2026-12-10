/* loop.c: a loop that calls add in lib.c. */
int add(int a, int b);
int sum_to(int n) {
    int s = 0;
    for (int i = 1; i <= n; i++)
        s = add(s, i);
    return s;
}
