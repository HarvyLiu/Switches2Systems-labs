/* lib.c: defines count and add, which main.c uses. */
int count;

int add(int a, int b) {
    count++;
    return a + b;
}
