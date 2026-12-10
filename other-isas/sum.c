int sum_to(int n) {
    int total = 0;
    for (int i = 1; i <= n; i++)
        total += i;
    return total;
}

int max(int a, int b) {
    if (a > b)
        return a;
    return b;
}

int main(void) {
    int s = sum_to(4);
    int m = max(s, 7);
    return m;
}
