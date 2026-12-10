// xv6cat fs.img PATH: copy the bytes of PATH inside the image to standard
// output. GIVEN code: it calls your namei and readi.
#include <stdio.h>
#include "fsread.h"

int main(int argc, char *argv[])
{
  if (argc != 3) {
    fprintf(stderr, "usage: xv6cat fs.img PATH\n");
    return 2;
  }
  load_image(argv[1]);
  uint inum = namei(argv[2]);
  if (inum == 0) {
    fprintf(stderr, "xv6cat: %s: not found\n", argv[2]);
    return 1;
  }
  struct dinode *ip = inode(inum);
  // 1000 bytes at a time, on purpose not a block size: most reads start in
  // the middle of a block and end in the next one.
  static char buf[1000];
  uint off = 0, n;
  while ((n = readi(ip, buf, off, sizeof buf)) > 0) {
    fwrite(buf, 1, n, stdout);
    off += n;
  }
  return 0;
}
