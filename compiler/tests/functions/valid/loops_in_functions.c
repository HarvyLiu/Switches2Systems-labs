int tri(int n) {
    int s = 0;
    for (int i = 1; i <= n; i = i + 1)
        s = s + i;
    return s;
}

int gcd(int a, int b) {
    while (b != 0) {
        int t = a % b;
        a = b;
        b = t;
    }
    return a;
}

int main(void) {
    return tri(12) + gcd(84, 36) - 2 * 2 + 18;
}
