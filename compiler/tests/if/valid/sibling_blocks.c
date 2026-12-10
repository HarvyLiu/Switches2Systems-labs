int main(void) {
    int r = 0;
    {
        int x = 1;
        r = r + x;
    }
    {
        int x = 20;
        r = r + x;
    }
    return r;
}
