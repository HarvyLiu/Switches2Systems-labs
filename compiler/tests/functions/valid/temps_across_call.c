int id(int x) {
    return x;
}

int main(void) {
    int a = 5;
    return a * 4 + (id(a) + id(3) * (id(2) + 1)) + id(id(12));
}
