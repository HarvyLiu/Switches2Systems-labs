# ELF test files (Part 35)

Made by `node scripts/make-images.mjs --elf` from the sources in `scripts/images/elf/` of the course repo. Do not edit these files by hand.

`make check-elf` runs `./emu tests/elf/NAME.elf` on each file. Your loader must run the first five and refuse the other 21: say why on standard error, run nothing, and exit with status 2. The broken files are listed in the order the course's loader checks them.

The programs are built with the course's `start.s` (it sets sp, calls `main` and stores its result to EXIT) and `link.ld`, with Part 17's gcc flags but no `-g` (`-march=rv32im -mabi=ilp32 -O2 -std=c17 -Wall -Wextra -ffreestanding`, linked `-nostdlib` with `-lgcc`), by riscv64-unknown-elf-gcc (13.2.0-11ubuntu1+12) 13.2.0 and GNU ld (2.42-1ubuntu1+6) 2.42 (s2s-toolchain:24.04). This `start.s` has no loop that zeroes `.bss`: in these files the zeros of `.bss` come from the loader, which copies `p_filesz` bytes from the file and fills the rest of `p_memsz` with zeros. The files marked "patched" are `hello.elf` with a few bytes changed or cut off by `scripts/make-images.mjs`; every other file came out of the compiler and linker as it is.

The expected results of the five good files come from the course's browser simulator, run on the bytes of the file's two PT_LOAD segments (the text at `0x00010000`, the data at `0x00020000`), with the PC starting at `e_entry` and sp at `0x00080000`. They are the same kind of file as in `../README.md`:

- `<name>.dump`: the registers at the end, `pc` and `x0` to `x31`.
- `<name>.out`: what the program printed on the console.
- `<name>.screen.bin`: the framebuffer at the end, only for `stripes`.

Each good file's two segments are exactly the two image files that Part 17's `objcopy` lines make from it (`make-images.mjs --elf` checks this), so `hello`, `tally`, `stripes` and `bss` end as their flat pairs do. Every file here is a whole number of 4-byte words and smaller than 64 KiB, so an emulator that has no ELF loader yet takes it as a text file and faults on its first word: the first four bytes of the file, which are not an RV32IM instruction. `images.txt` lists the files for the lab's `check/run.sh`, with `refused` under "stops" for a broken one; `images.json` adds how each was made.

## Files to run

| File | Bytes | How it was made | Your loader should |
|---|---|---|---|
| `hello.elf` | 9416 | Part 17's `hello.c` (`greeting` in `.rodata`, `counter` in `.data`, `zeros` in `.bss`: the 16 bytes from `p_filesz` to `p_memsz`), with `start.s`, the course's `out.c` (`put_char`, `put_str`, `put_hex`) and Part 17's `mem.c`, linked with `link.ld`. | run it: exits with code 0 |
| `tally.elf` | 9392 | The course's `tally.c`, built the same way: it counts the letters of a `.rodata` sentence into a 26-word `.bss` table and prints the counts of the letters in a `.data` string. Its data segment's `p_filesz`, 0x43, is not a multiple of 4. | run it: exits with code 0 |
| `stripes.elf` | 9308 | The course's `stripes.c`, built the same way. It paints diagonal stripes on the screen, so it has a `.screen.bin`. | run it: exits with code 0, with a screen |
| `bss.elf` | 9336 | The course's `bss.c`, built the same way: a `.bss` table of 64 words, the 256 bytes from `p_filesz` to `p_memsz` of the data segment. It prints how many of the 64 words are 0: 0x00000040 when the loader zero-fills them. In the file, the bytes after the segment's `p_filesz` are other sections, not zeros: a loader that copies `p_memsz` bytes from the file puts them in the table and prints a smaller count. | run it: exits with code 0 |
| `entry.elf` | 9416 | hello, linked with `entry.ld` (`link.ld` without `KEEP(*(.text.start))`) and `start.o` last, so `_start` is not the first instruction: `e_entry` is 0x00010268. It runs like hello only if the PC starts at `e_entry`. | run it: exits with code 0 |

## Files to refuse

hello.elf's data segment is program header 2 (at file offset 116): `p_offset` 0x2000, `p_filesz` 0x58, `p_memsz` 0x68. Its text segment is program header 1 (at file offset 84), 0x284 bytes at 0x00010000. Each broken file has one defect:

| File | Bytes | How it was made | Your loader should |
|---|---|---|---|
| `bad-short.elf` | 40 | Patched: the first 40 bytes of hello.elf, shorter than the 52-byte ELF header: `e_phentsize` and `e_phnum` (bytes 42-45) are past its end. | refuse it |
| `bad-magic.elf` | 9416 | Patched: hello.elf with byte 1, the 'E' (0x45) of the magic number, changed to 'X' (0x58). | refuse it |
| `bad-class.elf` | 9888 | hello built for RV64 (`-march=rv64im -mabi=lp64`) with the same `start.s` and `link.ld`: a real 64-bit ELF file (`EI_CLASS` = 2, ELFCLASS64). | refuse it |
| `bad-endian.elf` | 9416 | Patched: hello.elf with byte 5, `EI_DATA`, set to 2 (ELFDATA2MSB, big-endian). | refuse it |
| `bad-machine.elf` | 9416 | Patched: hello.elf with `e_machine` (bytes 18-19) set to 62, EM_X86_64. | refuse it |
| `bad-object.elf` | 2692 | `hello.o`, the object file of hello.c, not linked: `e_type` = 1 (ET_REL), and no program headers. | refuse it |
| `bad-phentsize.elf` | 9416 | Patched: hello.elf with `e_phentsize` (bytes 42-43) set to 56, the size of an ELF64 program header. Its program headers are still 32 bytes each. | refuse it |
| `bad-phdr.elf` | 64 | Patched: the first 64 bytes of hello.elf: the 52-byte ELF header and 12 bytes of the program header table, which is 96 bytes long (3 headers of 32 bytes at offset 52). The table runs past the end of the file. | refuse it |
| `bad-phoff-wrap.elf` | 9416 | Patched: hello.elf with `e_phoff` (bytes 28-31) set to 0xffffffe0, far past the end of the file: `e_phoff + e_phnum * 32` (3 headers) wraps around to 0x40 in 32 bits. | refuse it |
| `bad-filesz.elf` | 9416 | Patched: hello.elf with the data segment's `p_filesz` (bytes 132-135) set to 0x78, more than its `p_memsz`, 0x68. | refuse it |
| `bad-truncated.elf` | 8256 | Patched: the first 8256 bytes (0x2040) of hello.elf: the file ends inside the data segment, whose 0x58 bytes start at file offset 0x2000. | refuse it |
| `bad-offset-wrap.elf` | 9416 | Patched: hello.elf with the data segment's `p_offset` (bytes 120-123) set to 0xffffffc0, far past the end of the file: `p_offset + p_filesz` (0x58) wraps around to 0x18 in 32 bits. | refuse it |
| `bad-outside.elf` | 9416 | hello linked with `outside.ld` (`link.ld` with RAM at 0x00080000 instead of 0x00020000): its data segment starts at 0x00080000, the end of the machine's RAM. | refuse it |
| `bad-wrap.elf` | 9416 | Patched: hello.elf with the data segment's `p_vaddr` (program header 2, bytes 124-127) set to 0xffffff98: `p_vaddr + p_memsz` (0x68) wraps around to 0 in 32 bits. | refuse it |
| `bad-straddle.elf` | 9416 | Patched: hello.elf with the data segment's `p_vaddr` (bytes 124-127) set to 0x0007fff0: the segment starts inside RAM, but its 0x68 bytes run 0x58 bytes past RAM's end, 0x00080000. | refuse it |
| `bad-text-addr.elf` | 9416 | Patched: hello.elf with the text segment's `p_vaddr` (program header 1, bytes 92-95) set to 0x00010004, not 0x00010000. | refuse it |
| `bad-text-words.elf` | 9416 | Patched: hello.elf with the text segment's `p_filesz` and `p_memsz` (bytes 100-103 and bytes 104-107) set to 0x282: not a whole number of 4-byte words. | refuse it |
| `bad-entry.elf` | 9416 | Patched: hello.elf with `e_entry` (bytes 24-27) set to 0x00020000, the start of the data segment, not an instruction of the text. | refuse it |
| `bad-entry-low.elf` | 9416 | Patched: hello.elf with `e_entry` (bytes 24-27) set to 0x0000fffc, one word below the text. | refuse it |
| `bad-entry-odd.elf` | 9416 | Patched: hello.elf with `e_entry` (bytes 24-27) set to 0x00010002: inside the text, but not a multiple of 4. | refuse it |
| `bad-entry-end.elf` | 9416 | Patched: hello.elf with `e_entry` (bytes 24-27) set to 0x00010284, the first byte after the text (0x284 bytes from 0x00010000). | refuse it |
