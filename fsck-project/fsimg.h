// fsimg.h: load an xv6 file-system image (fs.img) into memory, and find
// its blocks and its on-disk inodes.
//
// GIVEN code: you call these functions; you do not need to change them.
// The fsck project ships the same fsimg.h and fsimg.c.
//
// The structs and constants come from xv6's own headers (kernel/fs.h and
// friends, copied unchanged from xv6-riscv; see LICENSE-xv6), so this code
// reads the disk exactly as the kernel and mkfs lay it out. xv6 is
// little-endian RISC-V; so are x86-64 and arm64, so the bytes in the image
// can be read straight into these structs.
#ifndef FSIMG_H
#define FSIMG_H

#include "kernel/types.h" // uint, ushort, uchar
#include "kernel/param.h" // FSSIZE: the most blocks an image may have
#include "kernel/fs.h"    // BSIZE, struct superblock, struct dinode, struct dirent, ...
#define stat xv6_stat     // xv6's struct stat, renamed (as mkfs does) so it
#include "kernel/stat.h"  // cannot clash with the host's; we need T_DIR,
#undef stat               // T_FILE and T_DEVICE from this header

extern uchar *img;           // the whole image, byte for byte
extern long imgsize;         // its size in bytes
extern struct superblock sb; // a copy of the superblock (block 1)
extern const char *imgname;  // the image's file name, for messages

// Read the image file at path into img with one fread, copy its
// superblock into sb, and check it: the magic number, a size that matches
// the file, and the layout's parts in order (with the log, sb.nlog
// blocks, between logstart and inodestart). On any problem it prints a
// message to stderr and exits with status 2.
void load_image(const char *path);

// The first byte of block b inside img. Exits with status 2 if b is not a
// block of the image (b >= sb.size).
uchar *block(uint b);

// On-disk inode inum, inside its inode block. Exits with status 2 if inum
// >= sb.ninodes. Inode 0 is never used; ROOTINO (1) is the root directory.
struct dinode *inode(uint inum);

#endif
