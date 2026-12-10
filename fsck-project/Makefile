# Makefile for the fsck project: check an xv6 file-system image.
#
# You write the checker's phases in fscheck.c (fscheck.h says what each
# must do and print). main.c, report.c, fsimg.c, the damage tool and the
# inode printer are given.
#
#   make                  build ./fscheck, ./fsdamage and ./xv6inode
#   ./fscheck images/fs.bin            check an image
#   ./fscheck -n IMG                   the same, without replaying the log
#   ./fsdamage -l                      list the damages and crash states
#   ./fsdamage images/fs.bin x.img bad_type    make a damaged copy
#   ./xv6inode images/fs.bin 1 2       print on-disk inodes (a given tool)
#   make test-inodes      checkpoint 1 (session 1): superblock, log header, inodes
#   make test-dirs        checkpoint 2 (session 2): directories, link counts, orphans
#   make test-bitmap      checkpoint 3 (session 3): the bitmap, and whole outputs
#   make test-crash       checkpoint 4 (session 3): crash images, log replay
#   make test             all four
#   make clean
#
# The tests write their damaged images to damaged/ and leave them there,
# so you can run ./fscheck on them yourself. The programs are native,
# built with AddressSanitizer and UBSan (Part 14).

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -g -O1 -I.
# Without -fno-sanitize-recover, a UBSan error would still let a program exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

PROGS := fscheck fsdamage xv6inode
HDRS  := fsimg.h kernel/types.h kernel/param.h kernel/fs.h kernel/stat.h

all: $(PROGS)

fscheck: main.c report.c fscheck.c fsimg.c fscheck.h $(HDRS)
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ main.c report.c fscheck.c fsimg.c

fsdamage: tools/fsdamage.c fsimg.c $(HDRS)
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ tools/fsdamage.c fsimg.c

xv6inode: xv6inode.c fsimg.c $(HDRS)
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ xv6inode.c fsimg.c

test-inodes test-dirs test-bitmap test-crash: test-%: $(PROGS)
	@bash tests/check.sh $*

test: $(PROGS)
	@bash tests/check.sh inodes dirs bitmap crash

clean:
	rm -f $(PROGS)
	rm -rf damaged

.PHONY: all test test-inodes test-dirs test-bitmap test-crash clean
