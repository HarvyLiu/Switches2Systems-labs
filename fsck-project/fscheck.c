// fscheck.c: YOUR checker. fscheck.h says what each function must do and
// gives every line it may print; main.c (given) calls them in order.
//
// The given helpers (fsimg.h) do the reading: sb is the superblock,
// block(b) points at block b, inode(i) at on-disk inode i. Nothing is ever
// written back to the image file.
//
// Plan your own bookkeeping. You will need, for example, to know which
// inode uses each data block (phases 3 and 6), how many directory entries
// name each inode, and which inodes the walk from the root reached
// (phases 4 and 5). calloc gives zeroed arrays once sb's sizes are known.
#include <stdlib.h>
#include <string.h>
#include "fscheck.h"

// Checkpoint inodes (session 1).
int check_superblock(void)
{
  // TODO inodes: do the inodes fit in their blocks? does the bitmap have a
  // bit for every block?
  return 1;
}

// Checkpoint inodes (session 1).
int check_log(void)
{
  // TODO inodes: read the header in block sb.logstart.
  return 0;
}

// Checkpoint crash (session 3).
void replay_log(void)
{
  // TODO crash: copy each logged block home, in memory.
}

// Checkpoint inodes (session 1).
void check_inodes(void)
{
  // TODO inodes: types, sizes, block addresses, blocks used twice, holes.
}

// Checkpoint dirs (session 2).
void check_dirs(void)
{
  // TODO dirs: walk the directories from the root.
}

// Checkpoint dirs (session 2).
void check_links(void)
{
  // TODO dirs: link counts, inodes the walk never reached, orphans.
}

// Checkpoint bitmap (session 3).
void check_bitmap(void)
{
  // TODO bitmap: each block's bit against what uses it.
}
