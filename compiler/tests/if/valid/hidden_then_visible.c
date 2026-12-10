int main(void) {
    int a = 2;
    int b;
    {
        a = 3;
        int a = 0;
        b = a;
    }
    return a * 3 + b;
}
