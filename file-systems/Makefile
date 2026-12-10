# Makefile for the file-systems lab: read an xv6 disk image on Linux.
#
# You write the functions in fsread.c. fsimg.c (load the image, find a
# block or an inode) and the four programs' main functions are given.
#
#   make                  build ./xv6sb, ./xv6ls, ./xv6cat and ./xv6inode
#   ./xv6sb images/fs.bin            the superblock and the layout
#   ./xv6ls images/fs.bin /a         list a directory (or one file)
#   ./xv6cat images/fs.bin /README   print a file
#   ./xv6inode images/fs.bin 1 2     print on-disk inodes (a given tool)
#   make test-layout      checkpoint 1: the layout from the superblock
#   make test-ls          checkpoint 2: list the root directory
#   make test-cat         checkpoint 3: files in the root, direct blocks
#   make test-indirect    checkpoint 4: a file that needs the indirect block
#   make test-paths       checkpoint 5: paths through subdirectories
#   make test             all five
#   make clean
#
# The programs are native, built with AddressSanitizer and UBSan (Part 14),
# so a bad index stops them with a report instead of a quiet wrong answer.

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -g -O1 -I.
# Without -fno-sanitize-recover, a UBSan error would still let a program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

PROGS := xv6sb xv6ls xv6cat xv6inode
HDRS  := fsimg.h fsread.h kernel/types.h kernel/param.h kernel/fs.h kernel/stat.h

all: $(PROGS)

xv6sb xv6ls xv6cat: %: %.c fsread.c fsimg.c $(HDRS)
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ $@.c fsread.c fsimg.c

xv6inode: xv6inode.c fsimg.c $(HDRS)
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ xv6inode.c fsimg.c

test-layout test-ls test-cat test-indirect test-paths: test-%: $(PROGS)
	@bash tests/check.sh $*

test: $(PROGS)
	@bash tests/check.sh layout ls cat indirect paths

clean:
	rm -f $(PROGS)

.PHONY: all test test-layout test-ls test-cat test-indirect test-paths clean
