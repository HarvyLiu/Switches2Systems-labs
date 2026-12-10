/* readcount: read a file in chunks with fread and print what each call returned. */
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
  if (argc != 3) {
    fprintf(stderr, "usage: %s file chunk\n", argv[0]);
    return 2;
  }
  FILE *f = fopen(argv[1], "rb");
  if (f == NULL) {
    perror(argv[1]);
    return 1;
  }
  size_t chunk = (size_t)atoi(argv[2]);
  unsigned char *buf = malloc(chunk);
  if (buf == NULL) {
    fclose(f);
    return 1;
  }
  size_t got;
  int call = 0;
  do {
    got = fread(buf, 1, chunk, f);
    call++;
    printf("call %d: asked for %zu, fread returned %zu\n", call, chunk, got);
  } while (got == chunk);
  printf("end of file reached: %s, error: %s\n", feof(f) ? "yes" : "no", ferror(f) ? "yes" : "no");
  free(buf);
  fclose(f);
  return 0;
}
