# linking-project: C meets assembly (Part 35 project)

You write `calls.s`, a file of RV32 functions in assembly, and link it with
C: C calls your functions, your functions call C, and both read the same
data by name. A test program checks every call the way the Part 8
calling-convention checker did, and runs on your own emulator. Then you
read what the assembler asked the linker to patch in `calls.o`, and what
the linker wrote.

| Checkpoint | You write in `calls.s` | Check with |
|---|---|---|
| 1. C calls assembly | `sum_words` (a loop), `mul_wide` (a 64-bit result), `sum9` (nine arguments) | `make test-cp1` |
| 2. Assembly calls C | `sum_squares` (calls C's `square` by name), `map_ints` (calls a C function through a pointer) | `make test-cp2` |
| 3. Data by name | `get_scale` (`%hi` and `%lo`), `bump_count` (`la`), the table `asm_primes`; then the four answers in `relocs.txt` | `make test-cp3` |

`calls.h` says what each function takes and returns, as C sees it.

## First: three files from Part 17

This folder has no `link.ld`, `start.s` or `console.c`: you wrote them in
`labs/bare-metal`, and your copies are the ones to use. Until they are
here, `make` only says so. Copy them once:

```
cp ../bare-metal/link.ld ../bare-metal/start.s ../bare-metal/console.c .
```

`mem.c` and `console.h` are the same files as in `labs/bare-metal`.

## What is here

- `calls.s`: yours. It starts with a comment and three TODO lines.
- `relocs.txt`: yours, for checkpoint 3.
- `calls.h`: the C view of `calls.s`, and of the C functions it uses.
- `demo.c`: `make run` calls each function once and prints the results.
- `tests/test.c`: the checks, one `PASS` or `FAIL` line each. It returns
  the number of `FAIL` lines, which `start.s` stores to the exit device.
- `tests/harness.s`: `check_call` (marker values in `s0`-`s11`, then a
  check that they, `sp` and the caller's frame came back unchanged),
  `check_call9`, `scribble` (junk in every register a caller may not rely
  on, and a count of calls that arrive with `sp` not a multiple of 16),
  and a **weak stand-in** for every name `calls.s` must define. Your
  `.globl` definition is strong, so it wins; until you write one, the
  stand-in links and the test says the name is missing.
- `tests/cside.c`: the C side: `square`, `negate`, `scale`, `count`.
- `tests/check.sh`: runs a test program on your emulator, then reads the
  relocation entries in `build/calls.o` and checks `relocs.txt` against
  your own build.

## The commands

```
make              build every program into build/
make run          build/demo on your emulator
make relocs       objdump -r of build/calls.o, then sum_squares, get_scale
                  and bump_count as objdump -d shows them in build/test.elf
make test-cp1     (and test-cp2, test-cp3) one checkpoint's checks
make test         all of them
make clean        remove build/
```

Each checkpoint has its own test program (`build/cp1.elf` and so on), so a
function that runs away in checkpoint 2 does not stop checkpoint 1's
checks. Run `make relocs` again after you change `calls.s`: the answers in
`relocs.txt` belong to your build, and `make test` works them out from it.

## Your emulator

The tests run, for each program,

```
$(EMU) -n 5000000 build/NAME.text.bin build/NAME.data.bin
```

`-n` stops a program that never ends after 5,000,000 instructions. `EMU`
is `../emu/emu` unless you say otherwise: `make test EMU=path`, or a line
`EMU = path` in a file `config.mk` next to the Makefile. With `LOAD=elf`
(`make test LOAD=elf`, or `LOAD = elf` in `config.mk`) they run
`build/NAME.elf` on the ELF loader you wrote in the loading chapter
instead. The checks and their results are the same.
