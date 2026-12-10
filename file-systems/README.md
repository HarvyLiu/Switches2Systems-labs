# Lab: read an xv6 disk image on Linux

The course's own lab (Part 34, chapter "File Systems: Blocks, Inodes and Directories"). You write a small reader, in C on Linux, for the disk image xv6 boots from: `xv6ls` lists a directory inside the image the way xv6's `ls` does, and `xv6cat` prints a file. Nothing runs xv6 here: the reader works on the image's bytes, layer by layer, as the kernel's `kernel/fs.c` does.

xv6-riscv (MIT license) by Frans Kaashoek, Robert Morris and Russ Cox, MIT. The headers in `kernel/` are copied unchanged from xv6-riscv at commit `fa2ddcb`; its license is in `LICENSE-xv6`.

## The image

`images/fs.bin` is a real xv6 `fs.img` (2,048,000 bytes; it is called `.bin` only so that tools treat it as binary). `make fs.img` in the pinned xv6 tree made it with mkfs; then one boot of xv6 (QEMU 8.2.2, in the course's Docker image) typed these commands into xv6's shell, and the image is what that boot left on the disk:

```
mkdir a
mkdir a/b
echo tmp > tmp
echo hi > a/f
ln a/f g
echo long > a/abcdefghijklmn
rm tmp
cat README > a/r
```

The tests compare your programs with what xv6 itself printed in that boot (its `ls` and `cat`), with mkfs's own output, and with the host files mkfs copied into the image (`tests/files/README` and `tests/files/usertests.bin`, which is xv6's `user/_usertests`).

## The files

| File | Whose | What |
|---|---|---|
| `fsimg.h`, `fsimg.c` | given | load the image and find blocks and inodes (below) |
| `fsread.h` | given | what each of your functions must do |
| `fsread.c` | **yours** | `print_layout`, `bmap`, `readi`, `ls_dir`, `dirlookup`, `namei` (and the given `print_entry`) |
| `xv6sb.c`, `xv6ls.c`, `xv6cat.c` | given | the programs' `main`s: they call your functions |
| `xv6inode.c` | given | a debugging tool: `./xv6inode images/fs.bin 1 2` prints inodes 1 and 2 as stored |
| `kernel/*.h` | xv6's | `struct superblock`, `struct dinode`, `struct dirent`, `BSIZE`, `NDIRECT`, `IPB`, ... |

**The given helpers** (`fsimg.h`; the fsck project ships the same two files):

- `void load_image(const char *path)`: reads the whole file into memory with one `fread`, copies block 1 into `sb` (a `struct superblock`), and checks the magic number, the size and the order of the layout's parts. On a problem it prints why and exits with status 2.
- `uchar *block(uint b)`: a pointer to the first byte of block `b` in memory. It exits with status 2 if `b` is not a block of the image.
- `struct dinode *inode(uint inum)`: a pointer to on-disk inode `inum`, inside its inode block. It exits with status 2 if `inum` is not below `sb.ninodes`.
- Globals: `img` (the image's bytes), `imgsize`, `sb`, `imgname`.

Your code only reads: nothing is ever written back to the file.

## The checkpoints

`make` builds the four programs (with AddressSanitizer and UBSan, as in Part 14). Then:

| Target | Checkpoint | What it runs |
|---|---|---|
| `make test-layout` | 1. The layout from the superblock: mkfs's `nmeta` line, then the course's map of the blocks | `./xv6sb images/fs.bin` |
| `make test-ls` | 2. List the root directory | `./xv6ls images/fs.bin /` |
| `make test-cat` | 3. Files in the root that fit in the direct blocks | `./xv6cat images/fs.bin /README` and `/g` |
| `make test-indirect` | 4. A file that needs the indirect block | `./xv6cat images/fs.bin /usertests` |
| `make test-paths` | 5. Paths through subdirectories, extra slashes, a 14-character name, a file whose blocks are not next to each other, and paths that do not exist | `./xv6ls` and `./xv6cat` on `/a`, `/a/b`, `/a/r`, ... |
| `make test` | all five | |

Each check prints one `PASS` or `FAIL` line. A `FAIL` line names the program, the path and the first difference: the first wrong line for `xv6ls`, or the first wrong byte for `xv6cat`, as an offset in the file with the file block it falls in. The starter fails every checkpoint (three "not found" checks in checkpoint 5 already pass, because the starter finds nothing at all). `make test` takes well under a second (measured in the course's Docker image on WSL2).

## Notes

- Paths start at the root. Like xv6's own path walk, skip any number of slashes between names (`//a/b/` is `/a/b`).
- A name in a directory entry has up to `DIRSIZ` (14) characters; a 14-character name has no `'\0'` after it.
- `xv6cat` asks `readi` for 1,000 bytes at a time, on purpose not a block size: most of its reads start in the middle of a block and end in the next one.
- To try your reader on an image of your own: run `make fs.img` in `~/labs/xv6-run` (or boot it with `make qemu`, make some files, and quit with Ctrl-A x), then `./xv6ls ~/labs/xv6-run/fs.img /`.
