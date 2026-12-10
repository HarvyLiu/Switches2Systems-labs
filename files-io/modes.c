/* modes: write the same three bytes in text mode ("w") and in binary mode ("wb"). */
#include <stdio.h>

int main(void) {
  const unsigned char bytes[] = {'a', '\n', 'b'};
  FILE *t = fopen("mode-w.out", "w");
  FILE *b = fopen("mode-wb.out", "wb");
  if (t == NULL || b == NULL) {
    perror("modes");
    return 1;
  }
  fwrite(bytes, 1, sizeof bytes, t);
  fwrite(bytes, 1, sizeof bytes, b);
  fclose(t);
  fclose(b);
  return 0;
}
