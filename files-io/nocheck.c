/* nocheck: lines.c without a single check. Do not copy this. */
#include <stdio.h>

int main(int argc, char *argv[]) {
  (void)argc;
  FILE *f = fopen(argv[1], "r");
  char line[16];
  fgets(line, sizeof line, f);
  printf("first call: [%s]\n", line);
  fclose(f);
  return 0;
}
