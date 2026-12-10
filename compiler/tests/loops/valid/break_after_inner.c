int main(void) {
    int n = 0;
    while (1) {
        for (int j = 0; j < 3; j = j + 1)
            n = n + 1;
        if (n > 7)
            break;
    }
    return n;
}
