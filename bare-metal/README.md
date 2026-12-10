# bare-metal: C with no operating system (Part 17)

In Part 16 you built an emulator for the course machine. Here you write C
for that machine, with no operating system and no C library, and run it on
your own emulator. This folder grows over four chapters:

| Chapter | You change | Check with |
|---|---|---|
| Why the Compiler Deleted My Writes (`mmio-from-c`) | `console.c`: make the device pointers `volatile` | `make asm`, `make test-mmio` |
| Sections and the Linker Script (`sections-linker`) | `link.ld`: put `.rodata`, `.data` and `.bss` in RAM | `hello.map`, `make test-sections` |
| Before main(): Startup Code (`startup`) | `start.s`: set `sp`, zero `.bss`, report `main`'s result to EXIT; and your emulator gains the EXIT device | `make dump`, `make hello-nomem`, `make test-startup` |
| Project: C Runs on Your Own Machine (`emu-project`) | `primes.c` (`put_dec`) and `sprite.c` (draw the sprite) | `make run`, `make test-project`, the course page |

Each file says what to do in a comment that starts with `TODO`.

## What is here

- `console.c`, `console.h`: `put_char`, `put_str`, `put_hex` and `get_key`
  through the console and keyboard devices, plus `stars` and `hi`, two
  small functions to read in assembly.
- `link.ld`: the linker script for the course machine's memory map.
- `start.s`: the startup code, the first instructions at `0x00010000`.
- `mem.c`: `memset`, `memcpy`, `memmove` and `memcmp`. There is no C
  library, but gcc may call these four by itself.
- The programs: `hello.c` (one variable of each kind), `answer.c` (returns
  42), `memtest.c` (tests `mem.c`), `primes.c` and `sprite.c`.
- `tests/check.sh`: the tests; `tests/*.out`: what `hello`, `memtest` and
  `primes` should print, as the course's browser simulator printed it.
- `tools/showfunc.awk`: prints one function from a `.s` file (`make asm`
  uses it).

## The commands

```
make                  build every program: NAME.elf, NAME.map and the two image files
make asm              stars, hi and get_key, as gcc compiles them at -O0 and at -O2
make dump             objdump -d and nm -n of hello.elf (make dump PROG=primes)
make run              run hello on your emulator (make run PROG=primes)
make hello-nomem      link hello without mem.c, to see the error
make test-mmio        (and test-sections, test-startup, test-project) one chapter's tests
make test             all the tests
make clean            remove everything make built
```

Every program is compiled with the course's pinned cross-compiler and flags:

```
riscv64-unknown-elf-gcc -march=rv32im -mabi=ilp32 -ffreestanding -nostdlib ... -lgcc
```

and becomes two image files, the format your Part 16 emulator loads:

- `NAME.text.bin`: the code (`objcopy -O binary -j .text`), loaded at `0x00010000`;
- `NAME.data.bin`: `.rodata` then `.data` (`objcopy -O binary -j .rodata -j .data`),
  loaded at `0x00020000`. `.bss` is in neither file.

## Your emulator

`make run` and the tests from `test-startup` on run the programs on your
Part 16 emulator, like this:

```
EMU NAME.text.bin NAME.data.bin NAME.screen.bin
```

It must print the console on standard output, write the 32 x 32 screen to
the third file (4096 bytes, little-endian `0x00RRGGBB`, row by row), and exit
with the exit code the program stored to EXIT (`0xFFFF000C`). The tests
ignore anything it prints after the program's own output, such as a
register dump.

By default the Makefile looks for `../emu/emu`. If yours is somewhere else,
say so on the command line:

```
make test EMU=../emu/emu
```

or once, in a file called `config.mk` in this folder:

```
EMU = ../emu/emu
```

## The browser

The course page for the project chapter opens your `NAME.text.bin` and
`NAME.data.bin` and runs them on the course's simulator, so you can compare
its console, screen and exit code with your emulator's. The files are read
by your browser; nothing is uploaded.
