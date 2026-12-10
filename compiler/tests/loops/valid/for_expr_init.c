int main(void) {
    int i;
    int n = 0;
    for (i = 0; i < 5; i = i + 1)
        n = n + 2;
    return n * 10 + i;
}
