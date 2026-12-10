// xv6inode fs.img INUM...: print on-disk inodes as they are stored: type,
// link count, size and the NDIRECT + 1 block addresses. A debugging tool,
// GIVEN code: it needs only fsimg.c.
#include <stdio.h>
#include <stdlib.h>
#include "fsimg.h"

int main(int argc, char *argv[])
{
  if (argc < 3) {
    fprintf(stderr, "usage: xv6inode fs.img INUM...\n");
    return 2;
  }
  load_image(argv[1]);
  for (int i = 2; i < argc; i++) {
    uint inum = atoi(argv[i]);
    struct dinode *ip = inode(inum);
    printf("inode %u: type %d nlink %d size %u\n  addrs", inum, ip->type, ip->nlink, ip->size);
    for (int k = 0; k < NDIRECT; k++)
      printf(" %u", ip->addrs[k]);
    printf(" | indirect %u\n", ip->addrs[NDIRECT]);
  }
  return 0;
}
