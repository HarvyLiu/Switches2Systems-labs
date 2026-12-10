// xv6ls fs.img PATH: list PATH inside the image the way xv6's ls does:
// a directory's entries, or one line for a file or a device.
// GIVEN code: it calls your namei, ls_dir and print_entry.
#include <stdio.h>
#include <string.h>
#include "fsread.h"

int main(int argc, char *argv[])
{
  if (argc != 3) {
    fprintf(stderr, "usage: xv6ls fs.img PATH\n");
    return 2;
  }
  load_image(argv[1]);
  uint inum = namei(argv[2]);
  if (inum == 0) {
    fprintf(stderr, "xv6ls: %s: not found\n", argv[2]);
    return 1;
  }
  struct dinode *ip = inode(inum);
  if (ip->type == T_DIR) {
    ls_dir(ip);
  } else {
    // The last name in the path, as user/ls.c's fmtname finds it.
    const char *name = strrchr(argv[2], '/');
    print_entry(name ? name + 1 : argv[2], inum);
  }
  return 0;
}
