/* common.c: built with -fcommon for make test-elf, so x is a COMMON
   symbol. */
int x;
int get(void) { return x; }
