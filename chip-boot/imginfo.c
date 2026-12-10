/* imginfo.c: print what image.c finds in a firmware image, in the same
 * words as `esptool --chip esp32c3 image_info` (esptool 4.7.0), so the two
 * can be compared line by line. It runs on your own computer.
 *
 *   ./imginfo watchdog.bin
 *
 * The lines after the blank line at the end are imginfo's own: where the
 * checksum byte is, and how many bytes come after it.
 */
#include <stdio.h>
#include <stdlib.h>
#include "image.h"

int main(int argc, char **argv) {
  if (argc != 2) { fprintf(stderr, "usage: %s image.bin\n", argv[0]); return 2; }
  FILE *f = fopen(argv[1], "rb");
  if (!f) { perror(argv[1]); return 1; }
  static uint8_t b[1 << 20];                       /* 1 MiB is plenty for these labs */
  size_t n = fread(b, 1, sizeof b, f);
  fclose(f);

  static struct image im;
  int r = image_parse(b, n, &im);
  if (r != IMAGE_OK) { printf("imginfo: %s: image_parse returned %d\n", argv[1], r); return 1; }

  printf("File size: %zu (bytes)\n", n);
  printf("Entry point: %08x\n", im.entry);
  printf("%u segments\n\n", im.nseg);
  for (uint32_t s = 0; s < im.nseg; s++)
    printf("Segment %u: len 0x%05x load 0x%08x file_offs 0x%08x\n",
           s + 1, im.seg[s].len, im.seg[s].load_addr, im.seg[s].header_off);
  if (im.checksum == im.computed) printf("Checksum: %02x (valid)\n", im.checksum);
  else printf("Checksum: %02x (invalid - calculated %02x)\n", im.checksum, im.computed);

  printf("\nimginfo: the checksum byte is at file offset 0x%x; %zu bytes come after it%s\n",
         im.checksum_off, n - im.checksum_off - 1, im.hash_appended ? " (the SHA-256)" : "");
  return 0;
}
