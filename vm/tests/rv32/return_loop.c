// return inside two loops leaves both loops and main at once: 43.
// (Part 37's tests never return from inside a loop.)
int main(void) {
    int i = 0;
    while (i < 10) {
        for (int j = 0; j < 5; j = j + 1)
            if (i == 3 && j == 2) return 40 + i;
        i = i + 1;
    }
    return 7;
}
