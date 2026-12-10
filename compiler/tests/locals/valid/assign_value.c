int main(void) {
    int a = 0;
    int b = (a = 5) + 1;
    return a * 10 + b;
}
