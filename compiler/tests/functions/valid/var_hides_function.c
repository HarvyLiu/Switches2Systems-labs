int f(void) {
    return 3;
}

int main(void) {
    int r = f();
    {
        int f = 4;
        r = r + f * 10;
    }
    return r + f();
}
