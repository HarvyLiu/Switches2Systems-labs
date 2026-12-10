int sp_aligned(void);

int add(int a, int b) {
    return a + b;
}

int main(void) {
    return add(10, sp_aligned()) + add(sp_aligned(), add(20, sp_aligned()));
}
