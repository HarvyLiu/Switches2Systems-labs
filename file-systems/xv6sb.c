// xv6sb fs.img: print the superblock, then the layout (your print_layout).
// GIVEN code.
#include <stdio.h>
#include "fsread.h"

int main(int argc, char *argv[])
{
  if (argc != 2) {
    fprintf(stderr, "usage: xv6sb fs.img\n");
    return 2;
  }
  load_image(argv[1]);
  printf("superblock: magic 0x%08x size %u nblocks %u ninodes %u nlog %u logstart %u inodestart %u bmapstart %u\n",
         sb.magic, sb.size, sb.nblocks, sb.ninodes, sb.nlog, sb.logstart, sb.inodestart, sb.bmapstart);
  print_layout();
  return 0;
}
