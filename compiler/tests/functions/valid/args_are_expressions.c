int sub(int a, int b) {
    return a - b;
}

int main(void) {
    int x = 10;
    return sub(x * 2, sub(x, 7));
}
