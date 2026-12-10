int main(void) {
    int n = 0;
    if (1) n = n + 1;
    if (0) n = n + 100;
    if (2 > 1) n = n + 2;
    if (1 && 0) n = n + 100;
    if (0 || 1) n = n + 4;
    if (!0) { n = n + 8; } else { n = n + 100; }
    return n;
}
