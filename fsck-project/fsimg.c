// fsimg.c: GIVEN code (see fsimg.h). The fsck project ships the same file.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fsimg.h"

uchar *img;
long imgsize;
struct superblock sb;
const char *imgname = "fs.img";

// The biggest image this reads: FSSIZE blocks (kernel/param.h), the size
// mkfs makes.
#define MAXIMG ((long)FSSIZE * BSIZE)

void load_image(const char *path)
{
  imgname = path;
  FILE *f = fopen(path, "rb");
  if (f == NULL) {
    perror(path);
    exit(2);
  }
  // One byte more than the biggest image, so a bigger file is noticed.
  img = malloc(MAXIMG + 1);
  if (img == NULL) {
    fprintf(stderr, "%s: out of memory\n", path);
    exit(2);
  }
  // One fread reads the whole file: it stops at the end of the file.
  imgsize = fread(img, 1, MAXIMG + 1, f);
  fclose(f);
  if (imgsize > MAXIMG) {
    fprintf(stderr, "%s: bigger than %ld bytes (FSSIZE is %d blocks of %d bytes)\n",
            path, MAXIMG, FSSIZE, BSIZE);
    exit(2);
  }
  if (imgsize < 2 * BSIZE) {
    fprintf(stderr, "%s: only %ld bytes, so no superblock\n", path, imgsize);
    exit(2);
  }
  memcpy(&sb, img + BSIZE, sizeof sb); // block 1
  if (sb.magic != FSMAGIC) {
    fprintf(stderr, "%s: not an xv6 file system (magic 0x%08x, want 0x%08x)\n",
            path, sb.magic, FSMAGIC);
    exit(2);
  }
  if ((long)sb.size * BSIZE != imgsize) {
    fprintf(stderr, "%s: the superblock says %u blocks (%ld bytes), the file has %ld bytes\n",
            path, sb.size, (long)sb.size * BSIZE, imgsize);
    exit(2);
  }
  // The log (a header block and at least one log block) must fit between
  // logstart and the first inode block.
  if (!(2 <= sb.logstart && sb.logstart < sb.inodestart &&
        2 <= sb.nlog && sb.nlog <= sb.inodestart - sb.logstart && sb.inodestart < sb.bmapstart &&
        sb.bmapstart < sb.size && sb.nblocks < sb.size && sb.ninodes > ROOTINO)) {
    fprintf(stderr, "%s: the superblock's layout is out of order\n", path);
    exit(2);
  }
}

uchar *block(uint b)
{
  if (b >= sb.size) {
    fprintf(stderr, "%s: block %u is outside the image (blocks 0-%u)\n", imgname, b, sb.size - 1);
    exit(2);
  }
  return img + (long)b * BSIZE;
}

struct dinode *inode(uint inum)
{
  if (inum >= sb.ninodes) {
    fprintf(stderr, "%s: inode %u does not exist (inodes 0-%u)\n", imgname, inum, sb.ninodes - 1);
    exit(2);
  }
  // IBLOCK and IPB come from kernel/fs.h: IPB inodes fit in one block.
  return (struct dinode *)block(IBLOCK(inum, sb)) + inum % IPB;
}
