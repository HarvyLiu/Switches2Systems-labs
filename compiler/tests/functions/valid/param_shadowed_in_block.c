int f(int a) {
    {
        int a = 10;
        a = a + 1;
    }
    return a + 11;
}

int main(void) {
    return f(1);
}
