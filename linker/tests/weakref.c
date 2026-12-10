/* weakref.c: a weak reference: no file has to define hook. */
extern void hook(void) __attribute__((weak));
int main(void) { if (hook) { hook(); return 1; } return 0; }
