int sq(int x) {
    return x * x;
}

int main(void) {
    return 1 + sq(3) * 2 + sq(sq(2));
}
