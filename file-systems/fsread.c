// fsread.c: your reader for xv6 disk images (see README.md).
//
// Everything here works on the image in memory: block(b) and inode(i)
// from fsimg.h give you pointers into it, and sb is its superblock.
// Nothing is ever written back.
#include <stdio.h>
#include <string.h>
#include "fsread.h"

// ---------------------------------------------------------------- given

void print_entry(const char *name, uint inum)
{
  struct dinode *ip = inode(inum);
  // %-*.*s: at most DIRSIZ characters of name (it may have no '\0'),
  // padded with spaces to DIRSIZ, as user/ls.c's fmtname pads it.
  printf("%-*.*s %d %u %u\n", DIRSIZ, DIRSIZ, name, ip->type, inum, ip->size);
}

// ---------------------------------------------------------------- yours

// Checkpoint 1 (make test-layout): two lines. The first is the line mkfs
// prints when it makes the image; the second is the course's map of the
// blocks, first and last block of each part:
//   nmeta N (boot, super, log blocks N, inode blocks N, bitmap blocks N) blocks N total N
//   boot 0 | super 1 | log A-B | inodes A-B | bitmap A-B | data A-B
// Work every number out from sb's fields. The superblock has no field for
// the bitmap's length or for the first data block: find them from the
// others.
void print_layout(void)
{
  uint nmeta = 0, nlog = 0, ninodeblocks = 0, nbitmap = 0; // TODO
  printf("nmeta %u (boot, super, log blocks %u, inode blocks %u, bitmap blocks %u) blocks %u total %u\n",
         nmeta, nlog, ninodeblocks, nbitmap, sb.nblocks, sb.size);
  // TODO: the second line
  printf("boot 0 | super 1 | todo\n");
}

// Checkpoints 2 and 3 (the first NDIRECT blocks), then 4 (the rest).
uint bmap(struct dinode *ip, uint bn)
{
  (void)ip, (void)bn; // TODO
  return 0;
}

// Checkpoints 2-4.
uint readi(struct dinode *ip, void *dst, uint off, uint n)
{
  (void)ip, (void)dst, (void)off, (void)n; // TODO
  return 0;
}

// Checkpoint 2 (make test-ls): a directory's bytes are struct dirents.
void ls_dir(struct dinode *dp)
{
  (void)dp; // TODO
}

// Checkpoint 3 (make test-cat).
uint dirlookup(struct dinode *dp, const char *name)
{
  (void)dp, (void)name; // TODO
  return 0;
}

// Checkpoints 3 and 5 (make test-paths). Like xv6's namex: skip slashes,
// look each name up in the directory reached so far.
uint namei(const char *path)
{
  if (strcmp(path, "/") == 0)
    return ROOTINO; // the starter only knows the root
  return 0;         // TODO
}
