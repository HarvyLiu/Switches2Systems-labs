int twice_c(int x);

int quad(int x) {
    return twice_c(twice_c(x)) + 1;
}
