int add(int a, int b) {
    return a + b;
}

int main(void) {
    return add(add(1, 2), add(add(3, 4), 5));
}
