int main(void) {
    int a = 2;
    {
        int b = a + 1;
        a = b * 2;
    }
    return a;
}
