int main(void) {
    int count = 0;
    for (int n = 2; n < 100; n = n + 1) {
        int prime = 1;
        for (int d = 2; d * d <= n; d = d + 1) {
            if (n % d == 0) {
                prime = 0;
                break;
            }
        }
        if (prime) count = count + 1;
    }
    return count;
}
