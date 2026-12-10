/* fn_as_void.c: can a void * hold a function? */
int twice(int x) {
    return 2 * x;
}

int main(void) {
    void *p = twice;
    return p != 0;
}
