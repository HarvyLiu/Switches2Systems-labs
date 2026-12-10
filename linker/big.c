/* big.c: 520 ints that start with a value. Linked before main.o, they
   push main.c's variables further into RAM. */
int pad[520] = {1};
