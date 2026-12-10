int main(void) {
    int count = 0;
    for (int i = 0; i < 4; i = i + 1) {
        int j = 0;
        while (1) {
            if (j == 2) break;
            j = j + 1;
        }
        count = count + j * 10 + 1;
    }
    return count;
}
