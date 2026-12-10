// fsread.h: the reader's functions. You write them in fsread.c (all but
// print_entry, which is given there). xv6sb, xv6ls and xv6cat call them.
#ifndef FSREAD_H
#define FSREAD_H

#include "fsimg.h"

// Checkpoint 1: print the image's layout, worked out from sb.
void print_layout(void);

// Checkpoints 2-4: the disk block that holds block bn of the file (bn 0
// holds its bytes 0-1023, bn 1 bytes 1024-2047, ...), or 0 if it has none.
uint bmap(struct dinode *ip, uint bn);

// Checkpoints 2-4: copy up to n bytes of the file, starting at byte off,
// into dst. Never reads past the end of the file (ip->size). Returns how
// many bytes it copied: 0 when off is at or past the end.
uint readi(struct dinode *ip, void *dst, uint off, uint n);

// Checkpoint 2: one print_entry line for every entry of directory dp, in
// the order they are stored.
void ls_dir(struct dinode *dp);

// Checkpoints 3 and 5: the inode number of the entry called name in
// directory dp, or 0 if there is none. name has at most DIRSIZ characters.
uint dirlookup(struct dinode *dp, const char *name);

// Checkpoints 3 and 5: the inode number of path, walked from the root
// directory ("/", "/README", "/a/b"), or 0 if it does not exist.
uint namei(const char *path);

// Given: print one line about inode inum, called name, the way xv6's ls
// prints it (user/ls.c): the name padded to DIRSIZ, then type, inode
// number and size. name may have DIRSIZ characters and no '\0'.
void print_entry(const char *name, uint inum);

#endif
