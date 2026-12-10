# Part 37 project: source to screen with your own tools

You have written three tools: an emulator (Part 17, `labs/emu`), an
assembler, `s2as` (Part 36, `labs/assembler`), and a compiler, `s2cc` (Part
37, `labs/compiler`). Until now `s2cc`'s output went through GNU as and ld,
with your Part 17 `start.s` and `link.ld`. In this project a C program goes
all the way through your own tools, with no GNU tool and no linker:

```
prog.c --s2cc--> prog.s --(crt0.s first)--> whole.s --s2as--> whole.text.bin --your emulator--> output and exit status
```

The one new file you write is `crt0.s`, the startup file. Then you check
the whole chain on every test program of `labs/compiler`, compare your
assembler's bytes with GNU's, and hunt three bugs (`bughunt/`).

You need: `labs/emu` at Part 17 (built: `make emu`), `labs/assembler` with
`make test` passing (`make s2as`), `labs/compiler` with `make test` passing
(`make s2cc`), and your Part 17 `labs/bare-metal` (its `start.s` and
`link.ld`).

## Setup

`config.mk` says where your three tools are:

```
S2CC = ../compiler/s2cc
S2AS = ../assembler/s2as
EMU  = ../emu/emu
```

Change a line if yours are somewhere else; a value on the command line
wins (`make test EMU=path`), but an environment variable does not. The
checks also use `labs/compiler`'s test programs, which they find next to
your `s2cc` (`../compiler/tests`).
`make` builds nothing here: it lists what `make test` still needs.

## Step 1: crt0.s, the startup file (make check-start)

The emulator starts at `0x00010000` with sp at `0x00080000` and every
other register 0, and stops when the program stores a word to EXIT. In
Part 17 your `start.s` ran first: it set sp, zeroed `.bss`, called `main`,
and stored `main`'s result to EXIT; `link.ld` put it first and gave it its
symbols (`__stack_top`, `__bss_start`, ...). Your assembler has no linker,
so here the startup code must be plain assembly that `s2as` accepts:
`.text`, no `.section`, no linker symbols, every address written out as a
number. And it goes first in the one file `s2as` reads.

Write `crt0.s` (crt0 is the traditional name of this file) from your
`start.s`, in this order:

1. `.text`, then `_start` (with `.globl _start`).
2. Set sp to `0x80000` with `li`. The emulator already starts sp there,
   but the startup file is what promises it to `main`; keep the line, as
   `start.s` did.
3. `call main`.
4. Store `main`'s result (`a0`) to EXIT, `0xFFFF000C`, with `sw`.
5. A loop that jumps to itself, in case the machine keeps running. Give it
   a label that starts with `.L`, such as `.Lhalt`: everything is one file
   now, so a plain `halt:` would clash with a C function called `halt`.
6. `putchar`, with `.globl putchar`: `int putchar(int c)` stores the byte
   in `a0` to CONSOLE_OUT, `0xFFFF0000`, with `sb`, and returns with `a0`
   still `c` (as C's `putchar` returns its argument). Compiled programs
   declare it as `int putchar(int c);` and call it like any function. (In
   Part 17, `put_char` in `console.c` did this in C.)

Leave out the `.bss` zeroing: the C that `s2cc` compiles has no global
variables, so nothing is in `.bss`.

`make check-start` runs two `main`s written by hand,
`tests/start/ret42.s` and `tests/start/put_a.s`: for each, `cat crt0.s
NAME.s > build/start/NAME.whole.s`, then your `s2as`, then your emulator
(`-n 1000000`). Both must exit with status 42, `put_a` printing `A` and
`ret42` nothing.

**One file, two line numbers.** `s2as` reads one file, so an error in the
compiled part is reported with its line in `whole.s`: line L of `prog.s`
is line L + N of `whole.s`, where N is the number of lines in your
`crt0.s` (`wc -l crt0.s`).

## Step 2: the whole chain (make check-chain)

For every program in `labs/compiler`'s `tests/STAGE/valid/` (all seven
stages): your `s2cc` writes `NAME.s`; `crt0.s` and `NAME.s` become one
file; your `s2as` makes the image; your emulator runs it with `-n
1000000`. The exit status, and the console output for the programs that
print, must be what gcc's build of the same program gave
(`labs/compiler/tests/expected.txt` and `NAME.out`, as in
`labs/compiler`). The emulator must print nothing on stderr. The two
programs that call `sp_aligned` get `labs/compiler`'s `tests/rt/check.s`
after their own code. The programs with a `NAME_client.c` are left out
(the check says which): that file is C for gcc, and joining it to your
code needs a linker.

When a program fails, the check prints why and a command to try it, such
as `make run F=../compiler/tests/if/valid/NAME.c`.

## Step 3: the same bytes as GNU's (make check-bytes)

First copy your Part 17 `link.ld` here:

```
cp ../bare-metal/link.ld .
```

For each image of steps 1 and 2, `make check-bytes` assembles the same
`whole.s` with GNU's tools and compares the text and data images with
yours, byte for byte:

```
riscv64-unknown-elf-as -march=rv32im -mabi=ilp32 whole.s -o whole.o
riscv64-unknown-elf-ld -m elf32lriscv -T link.ld whole.o -o whole.elf
riscv64-unknown-elf-objcopy -O binary -j .text whole.elf whole.text.bin
riscv64-unknown-elf-objcopy -O binary -j .rodata -j .data whole.elf whole.data.bin
```

Compare linked images, never a `.o`: in a `.o` file GNU's `call` is two
instructions (`auipc` and `jalr`), and the linker turns each one it can
into one `jal`, which is what your `s2as` writes (ld does this by default;
`ld --no-relax` keeps both instructions). At the first difference the
check prints the offset, both words, and GNU's `objdump -d` line there.

`make test` runs the three checks in order and stops at the first that
fails.

## Tools for your own programs and the bug hunt

| Command | What it does |
|---|---|
| `make run F=prog.c` | your chain: `s2cc`, `cat crt0.s prog.s`, `s2as`, your emulator; prints each command and the exit status |
| `make run S=prog.s` | the same, from assembly (`crt0.s` still goes first) |
| `make run W=whole.s` | a whole program that has its own start: `s2as`, emulator |
| `make gnu F=... S=... W=...` | GNU as + ld (your `link.ld`) + objcopy instead of `s2as` |
| `make gcc F=prog.c` | gcc -O0 instead of `s2cc` (its assembly in `build/gcc/`), then as `make gnu` |
| `make cmp F=... S=... W=...` | your `s2as` image against GNU's, from the same whole file: the first difference |
| `make cmp S=x.s IMG=y.text.bin` | that image file against GNU's (also with `W=`) |
| `make ... CRT0=other.s` | another startup file instead of `crt0.s` |

Everything goes into `build/`; `make clean` removes it.

`progs/primes.c` is a program to start with. Write your own that prints
(a times table, a picture in characters): only the C that `s2cc`
compiles, with `int putchar(int c);` declared at the top, and character
codes as numbers (65 is `A`, 10 a newline).

## The bug hunt

`bughunt/README.md` has three programs that a friend's chain got wrong,
each in a different stage: the compiler, the assembler, the startup file.
Find each stage by swapping one stage of the chain for one you trust and
running again.

## What the checks cannot see

They run your tools on test programs; they cannot see every mistake in
`crt0.s`. Leaving out `li sp` passes (the emulator already starts sp at
`0x80000`); so does a `putchar` that stores with `sw` instead of `sb` (the
emulator prints the low byte of any store to CONSOLE_OUT), a `putchar`
that returns 0 instead of `c` (no test uses what it returns), and a halt
loop without `.L` (no test has a function called `halt`). A `call` that
your `s2as` writes as `auipc` + `jalr` runs correctly everywhere; only
`check-bytes` sees it.

## The files

| File | What it is |
|---|---|
| `crt0.s` | yours (step 1) |
| `link.ld` | your Part 17 one, copied (step 3) |
| `config.mk` | where your tools are |
| `Makefile`, `check/run.sh` | the checks and the tools above (given) |
| `tests/start/` | the two hand-written mains of step 1, `expected.txt` and `put_a.out` |
| `progs/primes.c` | a program to run through your chain |
| `bughunt/` | the bug hunt |
