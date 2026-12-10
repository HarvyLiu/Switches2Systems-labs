/* main.c: the example program (a copy for the tests). It uses two names
   that lib.c defines. */
extern int count;
int add(int a, int b);

int total = 5;
int table[64];
static int hidden = 7;
const char msg[] = "hi";

int main(void) {
    count = add(total, hidden);
    table[1] = msg[0];
    hidden++;
    return count;
}
