int sq(int a) {
    a = a * a;
    return a;
}

int f(int a, int b) {
    int c = sq(b);
    return a + b + c - sq(a) + 1;
}

int main(void) {
    return f(3, 3);
}
