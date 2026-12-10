/* spin.c: keep the CPU busy with a fixed amount of work, then stop.
 * It never waits for anything, so it always wants the CPU, and it
 * prints nothing. Time it with the shell's time:
 *
 *   time ./spin
 */
int main(void) {
  volatile unsigned long sum = 0; /* volatile: really do every addition */
  for (unsigned long i = 0; i < 3000000000UL; i++) sum = sum + i;
  return 0;
}
