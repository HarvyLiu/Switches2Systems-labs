int main(void) {
    int a = 1;
    int b = 0 && (a = 9);
    int c = 1 || (a = 8);
    return a + b - c + 1;
}
