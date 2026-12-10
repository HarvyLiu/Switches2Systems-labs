// fscheck.h: the checker's phases. You write them in fscheck.c; main.c
// (given) calls them in this order, and report.c (given) prints the lines.
//
// Every problem is ONE line, printed with problem() in exactly one of the
// formats below (they are printf formats), and the checker goes on after
// it: fscheck reports every problem it finds, not just the first. The
// tests compare your lines with the expected ones, in order.
#ifndef FSCHECK_H
#define FSCHECK_H

#include "fsimg.h"

// ---- report.c (given) ----------------------------------------------------

// One problem line (printf-style, without the newline). Counts it.
void problem(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
// One orphan line: "orphan: " and the text. Counted apart from problems.
void orphan(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
// One note line: "note: " and the text. Not counted.
void note(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
// "directory", "file" or "device" for T_DIR, T_FILE or T_DEVICE.
const char *type_name(int type);

extern int nproblems; // problem() lines so far
extern int norphans;  // orphan() lines so far

// ---- fscheck.c (yours) ---------------------------------------------------
// The data blocks are blocks sb.size - sb.nblocks to sb.size - 1. Every
// block before them (boot, superblock, log, inodes, bitmap) is metadata.

// Checkpoint inodes. Phase 1: does the superblock's layout fit together?
// load_image (given) has already checked the magic number, the size and
// the order of the parts. Return 0 if the rest cannot be checked (main
// then prints "<image>: cannot check further" and exits with status 2),
// else 1. Formats:
//   superblock: %u inodes need %u inode blocks, but there are %u (blocks %u-%u)
//   superblock: bitmap blocks %u-%u have %u bits, fewer than the %u blocks
int check_superblock(void);

// Checkpoint inodes. Phase 2: the log header (block sb.logstart: an int n,
// then n block numbers). Return n if the log holds a committed transaction
// that can be replayed, else 0 (an empty log, or a bad header). Formats:
//   log: the header says %d blocks, but the log holds at most %u
//   log: entry %d names block %d, outside blocks %u-%u
// (at most: the smaller of sb.nlog - 1 and LOGBLOCKS, kernel/param.h, the
// size of the kernel's header; a count outside 0 to that is one line, and
// then read no entry. The blocks a transaction may log: the first inode
// block to the last block.)
int check_log(void);

// Checkpoint crash. Copy each logged block home, in memory only, as xv6's
// recovery does at boot. main calls it after check_log returned n > 0,
// unless the command line says -n. Prints nothing.
void replay_log(void);

// Checkpoint inodes. Phase 3: every inode 0 to sb.ninodes - 1, and the
// blocks each allocated inode (type not 0) uses. Formats:
//   inode 0: type is %d, but inode 0 is never used
//   inode %u: type is %d (want 0, 1, 2 or 3)
//   inode %u: size %u is larger than the largest file (%d bytes)
//   inode %u: direct block %d is block %u, outside the data blocks %u-%u
//   inode %u: indirect block is block %u, outside the data blocks %u-%u
//   inode %u: indirect entry %d is block %u, outside the data blocks %u-%u
//   block %u: used by inode %u and again by inode %u
//   inode %u: size %u needs file block %u, but its address is 0
// (an inode with a bad type: report it, and trust none of its addresses;
// a hole: report only the first missing file block)
void check_inodes(void);

// Checkpoint dirs. Phase 4: walk the directories from the root (inode 1),
// depth first, in the order their entries are stored, and count the
// entries that name each inode. Formats:
//   root: inode 1 has type %d, not a directory
//   directory %u: size %u is not a multiple of 16
//   directory %u: first entry is not "." naming itself
//   directory %u: second entry is not ".."
//   directory %u: ".." names inode %u, but its parent is %u
//   directory %u: entry "%s" names inode %u, past the last inode %u
//   directory %u: entry "%s" names inode %u, which is free
//   directory %u: entry "%s" names directory %u, which already has a name
// (the walk meets a directory's names in entry order: the first one met is
// its name, a later one is the problem)
void check_dirs(void);

// Checkpoint dirs. Phase 5: link counts, lost inodes and orphans, for
// every allocated inode. Formats:
//   inode %u: %s with nlink %d is not reachable from the root
//   inode %u: nlink is %d, but %d directory entry names it
//   inode %u: nlink is %d, but %d directory entries name it
// and, with orphan() (not a problem: xv6 frees it at the next boot):
//   inode %u, a %s with nlink 0 and no name; xv6 frees it at the next boot
void check_links(void);

// Checkpoint bitmap. Phase 6: every block's bit in the bitmap against what
// uses it. Formats (a run of neighboring blocks with the same problem is
// one line, "blocks %u-%u: ...", for the first and the last kinds):
//   block %u: metadata block, but free in the bitmap
//   blocks %u-%u: metadata blocks, but free in the bitmap
//   block %u: used by inode %u, but free in the bitmap
//   block %u: marked used in the bitmap, but nothing uses it
//   blocks %u-%u: marked used in the bitmap, but nothing uses them
void check_bitmap(void);

#endif
