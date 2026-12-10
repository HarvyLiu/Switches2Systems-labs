int sp_aligned(void);

int id(int x) {
    return x;
}

int main(void) {
    return sp_aligned() + 2 * (id(1) + sp_aligned()) + 10 * (1 + (2 + sp_aligned()));
}
