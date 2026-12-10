int putchar(int c);

/* A triangle of stars, four rows; returns how many stars it drew. */
int main(void) {
    int stars = 0;
    for (int row = 1; row <= 4; row = row + 1) {
        for (int col = 1; col <= 10; col = col + 1) {
            if (col > row)
                break;
            putchar(42);
            stars = stars + 1;
        }
        putchar(10);
    }
    return stars;
}
