# Project: check an xv6 file-system image

The course's own project (Part 34, chapter "Project: Check a File System Image"). You write `fscheck`, a checker in C on Linux for the disk image xv6 boots from. It reads the whole image and reports **every** inconsistency it finds, one line each: a superblock whose parts do not fit, a bad log header, bad inode types, block addresses outside the data blocks, blocks used twice, holes, directories without a proper `.` and `..`, wrong link counts, inodes no directory names, and a bitmap that disagrees with what the inodes use. Orphans (files unlinked while open when xv6 stopped) are reported as their own kind of line: xv6 frees them itself at the next boot, so they are not problems.

xv6-riscv (MIT license) by Frans Kaashoek, Robert Morris and Russ Cox, MIT. The headers in `kernel/` are copied unchanged from xv6-riscv at commit `fa2ddcb`; its license is in `LICENSE-xv6`. The idea of a checker for xv6 images comes from the File System Checker project of ostep-projects (https://github.com/remzi-arpacidusseau/ostep-projects/tree/master/filesystems-checker), which targets the older x86 xv6; this project, its checks, its messages and its tests are the course's own.

## The image

`images/fs.bin` is the image of the file-systems lab: a real xv6 `fs.img` (2,048,000 bytes) that mkfs made and one boot of xv6 (QEMU 8.2.2, in the course's Docker image) then changed with `mkdir a`, `mkdir a/b`, `echo hi > a/f`, `ln a/f g` and a few more commands. It is clean: `./fscheck images/fs.bin` must print `images/fs.bin: clean`.

The damaged images come from `./fsdamage`, the course's damage tool (`tools/fsdamage.c`; read it to see how each damage is made). `./fsdamage -l` lists its 19 damages and its 2 crash states. The crash states are what a crash in the middle of xv6's commit of `echo hi > f` leaves on the disk; each is byte for byte the image that a real crash of xv6 left (stopped with gdb at that point, in the course's Docker image).

## The files

| File | Whose | What |
|---|---|---|
| `fscheck.h` | given | what each of your functions must do, and every line it may print |
| `fscheck.c` | **yours** | `check_superblock`, `check_log`, `replay_log`, `check_inodes`, `check_dirs`, `check_links`, `check_bitmap` |
| `main.c`, `report.c` | given | `fscheck`'s `main` (it calls your phases in order and prints the summary line); `problem()`, `orphan()`, `note()` |
| `fsimg.h`, `fsimg.c` | given | load the image and find blocks and inodes: the same two files as in the file-systems lab |
| `tools/fsdamage.c` | given | the damage tool |
| `xv6inode.c` | given | a debugging tool: `./xv6inode images/fs.bin 1 2` prints inodes 1 and 2 as stored |
| `kernel/*.h` | xv6's | `struct superblock`, `struct dinode`, `struct dirent`, `BSIZE`, `IPB`, `BPB`, `BBLOCK`, ... |

`fscheck [-n] IMAGE` exits with status 0 when it found no problems (orphans and a committed transaction in the log are not problems), 1 when it found some, and 2 when the image cannot be checked. Before the other checks it replays a committed transaction from the log, in memory, as xv6 does at boot; `-n` checks the disk as it is instead. Your code only reads the image file: it never writes it back.

## The checkpoints

`make` builds `fscheck`, `fsdamage` and `xv6inode` (with AddressSanitizer and UBSan, as in Part 14). Then:

| Target | Session | Checkpoint | What it checks |
|---|---|---|---|
| `make test-inodes` | 1 | 1. Superblock, log header, inodes | only your superblock, log and inode lines, on the clean image and 11 damaged ones |
| `make test-dirs` | 2 | 2. Directories, link counts, orphans | only your directory, link-count and orphan lines, on the clean image and 8 damaged ones |
| `make test-bitmap` | 3 | 3. The bitmap, and the whole output | every line and the exit status, on the clean image, the 19 damages and 3 images with several damages at once |
| `make test-crash` | 3 | 4. Crash images | the two crash states, with and without `-n` |
| `make test` | | all four | |

Each check prints one `PASS` or `FAIL` line. A `FAIL` line names the damage and the first line that differs from what the course's checker printed (`tests/expected/<case>.txt`). The images stay in `damaged/`, so you can run `./fscheck damaged/bad_type.img` yourself. The starter passes only the checks on the clean image: it finds nothing at all. `make test` takes about a second (measured in the course's Docker image on WSL2).

## Notes

- The data blocks are blocks `sb.size - sb.nblocks` to `sb.size - 1` (47-1999 here). The bitmap marks every block before them used too.
- A directory's entries are 16 bytes each (`struct dirent`); an entry with `inum` 0 is a free slot. A name has up to `DIRSIZ` (14) characters and no `'\0'` after a 14-character one.
- What `nlink` counts in xv6: one for each directory entry that names the inode, except `.`. So a file's `nlink` is its number of names; a directory's is 1 (its name in its parent) plus one for each subdirectory's `..`; the root's own `..` names the root.
- The log header (block 2 here) is an `int n` and then `n` block numbers; log block `i` (blocks 3, 4, ...) holds the new contents of the `i`-th of them.
- To try your checker on images of your own: `make fs.img` in `~/labs/xv6-run`, or the `fs.img` a crash left in your crash-consistency lab folder (copy it first: the lab's tests make a new one).
