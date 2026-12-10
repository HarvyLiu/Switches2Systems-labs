// fsdamage: the course's damage tool. GIVEN code, not yours: read it to see
// exactly how each damage is made.
//
//   ./fsdamage -l                          list the damages and crash states
//   ./fsdamage in.img out.img NAME...      copy in.img to out.img with each
//                                          NAME applied, in order
//
// Each damage is one small function that changes the image in memory. It
// finds its victims by name in the root directory (README, cat, ...; "a"
// for the two damages that need the directory a), so it works on any image
// mkfs made. The two crash states rebuild, without running xv6, the disk
// that a crash in the middle of xv6's first commit of "echo hi > f" leaves
// (see crash_state below).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fsimg.h"

static void setbit(uint b, int v)
{
  uchar *p = &block(BBLOCK(b, sb))[(b % BPB) / 8];
  if (v)
    *p |= 1 << (b % 8);
  else
    *p &= ~(1 << (b % 8));
}

// The entry called name in directory dnum. Only its first block is
// searched: enough for the root and "a" of the images mkfs makes.
static struct dirent *entry(uint dnum, const char *name)
{
  struct dinode *dp = inode(dnum);
  struct dirent *de = (struct dirent *)block(dp->addrs[0]);
  for (uint k = 0; k < BSIZE / sizeof *de && k * sizeof *de < dp->size; k++)
    if (de[k].inum != 0 && strncmp(de[k].name, name, DIRSIZ) == 0)
      return &de[k];
  fprintf(stderr, "fsdamage: no entry \"%s\" in directory %u\n", name, dnum);
  exit(1);
}

static uint inum_of(const char *name) { return entry(ROOTINO, name)->inum; }

// ---- the 19 damages -------------------------------------------------------

static void sb_ninodes(void)
{
  ((struct superblock *)block(1))->ninodes = 300;
  sb.ninodes = 300;
}
static void bad_type(void) { inode(inum_of("README"))->type = 7; }
static void direct_out(void) { inode(inum_of("cat"))->addrs[1] = sb.size; }
static void direct_meta(void) { inode(inum_of("echo"))->addrs[1] = sb.bmapstart; }
static void indirect_out(void) { inode(inum_of("grep"))->addrs[NDIRECT] = 3000; }
static void indirect_entry_out(void)
{
  ((uint *)block(inode(inum_of("usertests"))->addrs[NDIRECT]))[2] = 99999;
}
static void bitmap_clear(void) { setbit(inode(inum_of("README"))->addrs[0], 0); }
static void bitmap_leak(void) { setbit(sb.size - 1, 1); }
static void double_use(void) { inode(inum_of("ls"))->addrs[0] = inode(inum_of("cat"))->addrs[0]; }
static void bad_dot(void) { entry(inum_of("a"), ".")->inum = inum_of("README"); }
static void root_dotdot(void) { entry(ROOTINO, "..")->inum = inum_of("README"); }
static void nlink_high(void) { inode(inum_of("README"))->nlink = 2; }
static void lost_file(void) { entry(ROOTINO, "wc")->inum = 0; }
static void entry_to_free(void) { inode(inum_of("kill"))->type = 0; }
static void orphan(void) // what "unlink zombie" leaves while zombie is open
{
  struct dirent *de = entry(ROOTINO, "zombie");
  inode(de->inum)->nlink = 0;
  memset(de, 0, sizeof *de);
}
static void dir_twice(void) { entry(ROOTINO, "README")->inum = inum_of("a"); }
static void size_hole(void) { inode(inum_of("README"))->size = 5 * BSIZE; }
static void size_tail(void) { inode(inum_of("README"))->size = 3 * BSIZE + 1; }
static void log_garbage(void)
{
  int *head = (int *)block(sb.logstart);
  head[0] = 2; // two blocks logged: their homes are
  head[1] = 1; // block 1, the superblock, and
  head[2] = sb.logstart + 1; // the first log block
}

// ---- the 2 crash states ---------------------------------------------------
// The first transaction of "echo hi > f" is the shell's open("f",
// O_CREATE|O_WRONLY|O_TRUNC). It allocates an inode (ialloc), fills it in,
// adds the entry "f" to the root (dirlink: the first free slot, or a new
// one at the end), and writes the root's inode back. log_write records the
// blocks in that order, each once: the new inode's block, the root's
// directory block, the root's inode block. commit() then writes the new
// versions into the log (log slots 1, 2, ...), writes the header (the
// commit point), and installs the blocks home one by one.
// installed: how many of the blocks had gone home when xv6 stopped.
static void crash_state(int installed)
{
  uchar *new = malloc(imgsize); // the image as the transaction leaves it
  memcpy(new, img, imgsize);
  uchar *saved = img;
  img = new; // inode() and block() now find their blocks in the new image

  uint inum = 1;
  while (inum < sb.ninodes && inode(inum)->type != 0)
    inum++;
  if (inum == sb.ninodes) {
    fprintf(stderr, "fsdamage: no free inode\n");
    exit(1);
  }
  struct dinode *ip = inode(inum);
  memset(ip, 0, sizeof *ip);
  ip->type = T_FILE;
  ip->nlink = 1;

  struct dinode *root = inode(ROOTINO);
  struct dirent *de = (struct dirent *)block(root->addrs[0]);
  uint k = 0;
  while (k < BSIZE / sizeof *de && k * sizeof *de < root->size && de[k].inum != 0)
    k++;
  if (k >= BSIZE / sizeof *de) {
    fprintf(stderr, "fsdamage: the root's first block is full\n");
    exit(1);
  }
  if (k * sizeof *de == root->size)
    root->size += sizeof *de;
  memset(&de[k], 0, sizeof de[k]);
  strncpy(de[k].name, "f", DIRSIZ);
  de[k].inum = inum;

  uint logged[3] = {IBLOCK(inum, sb), root->addrs[0], IBLOCK(ROOTINO, sb)};
  img = saved;
  int n = 0;
  int *head = (int *)block(sb.logstart);
  for (int i = 0; i < 3; i++) {
    int seen = 0;
    for (int j = 0; j < n; j++)
      seen |= head[1 + j] == (int)logged[i];
    if (seen)
      continue; // log_write absorbs a block it already holds
    memcpy(block(sb.logstart + 1 + n), new + (long)logged[i] * BSIZE, BSIZE);
    head[1 + n] = logged[i];
    n++;
  }
  head[0] = n; // the commit point
  for (int i = 0; i < installed && i < n; i++)
    memcpy(block(head[1 + i]), block(sb.logstart + 1 + i), BSIZE);
  free(new);
}
static void crash_after_commit(void) { crash_state(0); }
static void crash_mid_install(void) { crash_state(1); }

static struct {
  const char *name;
  void (*fn)(void);
  const char *what;
} damages[] = {
  {"sb_ninodes", sb_ninodes, "the superblock says 300 inodes"},
  {"bad_type", bad_type, "README's inode gets type 7"},
  {"direct_out", direct_out, "cat's direct block 1 is the first block past the image"},
  {"direct_meta", direct_meta, "echo's direct block 1 points at the bitmap block"},
  {"indirect_out", indirect_out, "grep's indirect block points past the image"},
  {"indirect_entry_out", indirect_entry_out, "entry 2 of usertests' indirect block points past the image"},
  {"bitmap_clear", bitmap_clear, "README's first block is marked free in the bitmap"},
  {"bitmap_leak", bitmap_leak, "the last block is marked used, but nothing uses it"},
  {"double_use", double_use, "ls's direct block 0 becomes cat's direct block 0"},
  {"bad_dot", bad_dot, "the \".\" of directory a names README"},
  {"root_dotdot", root_dotdot, "the root's \"..\" names README"},
  {"nlink_high", nlink_high, "README's nlink becomes 2"},
  {"lost_file", lost_file, "wc's directory entry is erased"},
  {"entry_to_free", entry_to_free, "kill's inode is marked free, its entry stays"},
  {"orphan", orphan, "zombie unlinked while open: entry erased, nlink 0"},
  {"dir_twice", dir_twice, "README's entry names directory a"},
  {"size_hole", size_hole, "README's size grows past its blocks"},
  {"size_tail", size_tail, "README's size ends 1 byte into a 4th block"},
  {"log_garbage", log_garbage, "the log header names the superblock and a log block"},
  {NULL, NULL, NULL}, // crash states after this
  {"crash_after_commit", crash_after_commit, "echo hi > f: stopped right after the commit"},
  {"crash_mid_install", crash_mid_install, "echo hi > f: stopped after 1 block went home"},
};
#define NDAMAGES (int)(sizeof damages / sizeof damages[0])

int main(int argc, char *argv[])
{
  if (argc == 2 && strcmp(argv[1], "-l") == 0) {
    printf("damages:\n");
    for (int i = 0; i < NDAMAGES; i++) {
      if (damages[i].name == NULL)
        printf("crash states:\n");
      else
        printf("  %-20s %s\n", damages[i].name, damages[i].what);
    }
    return 0;
  }
  if (argc < 4) {
    fprintf(stderr, "usage: fsdamage in.img out.img NAME... | fsdamage -l\n");
    return 2;
  }
  load_image(argv[1]);
  for (int a = 3; a < argc; a++) {
    int i = 0;
    while (i < NDAMAGES && (damages[i].name == NULL || strcmp(damages[i].name, argv[a]) != 0))
      i++;
    if (i == NDAMAGES) {
      fprintf(stderr, "fsdamage: no damage called %s (fsdamage -l lists them)\n", argv[a]);
      return 2;
    }
    damages[i].fn();
  }
  FILE *f = fopen(argv[2], "wb");
  if (f == NULL || fwrite(img, 1, imgsize, f) != (size_t)imgsize || fclose(f) != 0) {
    perror(argv[2]);
    return 2;
  }
  return 0;
}
