/* ptr.c: pointers kept in variables (to a string, to count in lib.c, to
   an element of table in main.c), and an element far into an array. */
const char *greet = "hello";
extern int count;
extern int table[];
int *where = &count;
int *slot = &table[3];
static int far_away[1200];

const char *pick(void) { *where += 1; *slot = 2; return greet; }
int bump_far(void) { return ++far_away[1100]; }
int get_third(void) { return far_away[3]; }
