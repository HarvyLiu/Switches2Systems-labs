/* void_arith.c: what is p + 1, when p is a void *? */
int main(void) {
    int a[2] = {1, 2};
    void *p = a;
    void *q = p + 1;
    return q == p;
}
