/* test_check.c: does your check_round notice each kind of problem?
 *   ./test_check NAME     prints one PASS or FAIL line; exit 0 if PASS */
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "../check.h"

static char line[200];

/* Run check_round with its printf going into line. */
static int call(int round, const int *count, int ntiles, const Image *out, const Image *ref) {
  fflush(stdout);
  FILE *tmp = tmpfile();
  int saved = dup(1);
  dup2(fileno(tmp), 1);
  int r = check_round(round, count, ntiles, out, ref);
  fflush(stdout);
  dup2(saved, 1);
  close(saved);
  rewind(tmp);
  line[0] = '\0';
  if (fgets(line, sizeof line, tmp) == NULL) line[0] = '\0';
  line[strcspn(line, "\n")] = '\0';
  int more = fgetc(tmp) != EOF;
  fclose(tmp);
  return more ? -2 : r; /* -2: printed more than one line */
}

static int expect(const char *what, int r, int want_r, const char *want_line) {
  if (r == -2) { printf("FAIL  %s: check_round printed more than one line\n", what); return 1; }
  if (r != want_r) { printf("FAIL  %s: check_round returned %d, want %d\n", what, r, want_r); return 1; }
  if (strcmp(line, want_line) != 0) {
    printf("FAIL  %s: it printed \"%s\", want \"%s\"\n", what, line, want_line);
    return 1;
  }
  printf("PASS  %s\n", what);
  return 0;
}

int main(int argc, char *argv[]) {
  unsigned char a[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}, b[12];
  memcpy(b, a, sizeof a);
  Image out = {2, 2, a}, ref = {2, 2, b};
  const char *n = argc == 2 ? argv[1] : "";
  if (strcmp(n, "right") == 0) {
    int count[4] = {1, 1, 1, 1};
    return expect("every tile once and the same picture: no line, returns 0",
                  call(3, count, 4, &out, &ref), 0, "");
  }
  if (strcmp(n, "lost") == 0) {
    int count[4] = {1, 1, 0, 2};
    return expect("tile 2 lost: the first bad count is reported",
                  call(7, count, 4, &out, &ref), 1, "FAIL  round 7: tile 2 was done 0 times (want 1)");
  }
  if (strcmp(n, "twice") == 0) {
    int count[4] = {1, 2, 1, 1};
    return expect("tile 1 done twice",
                  call(12, count, 4, &out, &ref), 1, "FAIL  round 12: tile 1 was done 2 times (want 1)");
  }
  if (strcmp(n, "picture") == 0) {
    int count[4] = {1, 1, 1, 1};
    b[11] = 99; /* the last byte differs */
    return expect("right counts, but the last byte of the picture differs",
                  call(1, count, 4, &out, &ref), 1, "FAIL  round 1: the picture differs from the one-thread result");
  }
  fprintf(stderr, "usage: test_check right|lost|twice|picture\n");
  return 2;
}
