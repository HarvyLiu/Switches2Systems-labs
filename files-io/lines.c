/* lines: read a text file with fgets and show what each call returned. */
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[]) {
  if (argc != 2) {
    fprintf(stderr, "usage: %s file\n", argv[0]);
    return 2;
  }
  FILE *f = fopen(argv[1], "r");
  if (f == NULL) {
    perror(argv[1]);
    return 1;
  }
  char line[16]; /* room for 15 characters and the zero */
  int call = 0;
  while (fgets(line, sizeof line, f) != NULL) {
    call++;
    size_t len = strlen(line);
    int has_newline = len > 0 && line[len - 1] == '\n';
    if (has_newline) line[len - 1] = '\0'; /* show the text without it */
    printf("call %d: %2zu bytes, newline %-3s [%s]\n", call, len, has_newline ? "yes" : "no", line);
  }
  if (ferror(f)) {
    perror(argv[1]);
    fclose(f);
    return 1;
  }
  fclose(f);
  return 0;
}
