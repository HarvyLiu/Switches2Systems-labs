int main(void) {
    int a = 1;
    {
        int a = 2;
        a = a + 10;
    }
    return a;
}
