int main(void) {
    int a = 6;
    int b = 5;
    int c = 4;
    int d = 3;
    int e = 2;
    int f = 1;
    return ((a - b) * 100 + (c - d) * 10 + (e - f)) % 256;
}
