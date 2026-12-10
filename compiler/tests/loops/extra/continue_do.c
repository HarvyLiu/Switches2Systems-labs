int main(void) {
    int i = 0;
    int n = 0;
    do {
        i = i + 1;
        if (i < 4) continue;
        n = n + 1;
    } while (i < 6);
    return n * 10 + i;
}
