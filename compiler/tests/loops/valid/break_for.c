int main(void) {
    int i;
    for (i = 0; i < 100; i = i + 1)
        if (i * i > 50) break;
    return i;
}
