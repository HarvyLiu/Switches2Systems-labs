int f(int a, int b) {
    a = a + b;
    {
        int a = 1000;
        b = a - 999;
    }
    return a * 10 + b;
}

int main(void) {
    return f(3, 4);
}
