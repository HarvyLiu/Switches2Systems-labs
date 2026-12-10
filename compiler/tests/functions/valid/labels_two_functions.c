int pos(int x) {
    if (x > 0) return 1;
    return 0;
}

int neg(int x) {
    if (x < 0) return 1;
    return 0;
}

int main(void) {
    return pos(5) * 10 + neg(-5) + (pos(-1) || neg(1)) * 100;
}
