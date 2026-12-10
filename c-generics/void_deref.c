/* void_deref.c: what is *p, when p is a void *? */
int main(void) {
    int x = 7;
    void *p = &x;
    int y = *p;
    return y;
}
