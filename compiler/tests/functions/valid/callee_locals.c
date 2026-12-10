int mess(int x) {
    int a = 100;
    int b = 200;
    int c = 300;
    return x + a + b + c - 600;
}

int main(void) {
    int a = 1;
    int b = 2;
    int c = 3;
    int r = mess(4);
    return a * 100 + b * 10 + c + r;
}
