/*
 * answer.c: the smallest program. Its result goes to start.s, which
 * stores it to the exit device, and your emulator exits with it:
 *   make run PROG=answer
 */
int main(void) {
  return 6 * 7;
}
