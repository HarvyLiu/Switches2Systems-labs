/* devfull: write 768 bytes to a file and report every return value. */
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[]) {
  if (argc != 2) {
    fprintf(stderr, "usage: %s file\n", argv[0]);
    return 2;
  }
  unsigned char data[768];
  memset(data, 0x7f, sizeof data);
  FILE *f = fopen(argv[1], "wb");
  if (f == NULL) {
    perror(argv[1]);
    return 1;
  }
  size_t put = fwrite(data, 1, sizeof data, f);
  printf("fwrite returned %zu of %zu\n", put, sizeof data);
  int rc = fclose(f);
  printf("fclose returned %d\n", rc);
  if (rc != 0) {
    perror(argv[1]);
    return 1;
  }
  return 0;
}
