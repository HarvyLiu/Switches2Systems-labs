int main(void) {
    int count = 0;
    for (int i = 0; i < 5; i = i + 1) {
        if (i == 2) continue;
        for (int j = 0; j < 5; j = j + 1) {
            if (j == 1) continue;
            count = count + 1;
        }
    }
    return count;
}
