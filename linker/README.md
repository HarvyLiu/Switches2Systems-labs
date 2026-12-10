# linker: minild, a tiny static linker (Part 35)

In Part 17 GNU ld linked your programs with `link.ld`, and objcopy cut
the result into the two image files your emulator loads. Here you build
the core of a linker that does the same job for small RV32 programs:
`minild` reads the object files, gives every section an address, decides
which definition of each name counts, patches every relocation entry, and
writes `NAME.text.bin` and `NAME.data.bin`. The tests link the same
objects with GNU ld (with `--no-relax`) and check that your images are
the same, byte for byte, and that they run on your emulator.

| Checkpoint | Chapter | You write | Check with |
|---|---|---|---|
| A. Read an object file | elf | `show_header`, `show_sections`, `show_symbols` in `elfshow.c` (`minild -h`, `-S`, `-s`) | `make test-elf` |
| B. Strong and weak | relocation | `define()` in `link.c` | `make test-resolve` |
| C. The fields | relocation | `u_type`, `i_type`, `s_type`, `b_type`, `j_type` in `link.c` | `make test-fields` |
| D. Relocation entries | relocation | `relocate()` in `link.c` | `make test-relocs` |
| E. Run it | relocation | nothing new: whole images, then your emulator | `make test-run` |

## What is here

- `minild.c`: the given part of the linker: it reads and checks the files
  (every offset and count, so your code can trust them), lays out the
  sections, collects the symbols, finds each relocation entry, applies
  the PC-relative pairs (`R_RISCV_PCREL_HI20` and `_LO12`) with your field
  writers, and writes the images. `minild.h` says what each of your
  functions gets and must do.
- `elfshow.c`, `link.c`: yours. Each starts with stubs and a `TODO` for
  its checkpoint.
- `main.c`, `lib.c`, `big.c`: the chapters' example program. Build and
  link them by hand as the chapters show; the tests have their own copies
  in `tests/`, so your experiments here do not change them.
- `start.s` and `link.ld`: the course's startup code (nine lines: set
  `sp`, call `main`, store its result to the exit device, stop) and the
  course's linker script. **These two are given whole.** `link.ld` is the
  map you wrote in Part 17, and the Part 17 chapters (sections-linker,
  startup) already print its rules; minild has the same rules built in,
  so a fixed copy is what both linkers must agree on. Do not change
  either one: the tests use them.
- `tests/`: the test programs (`.c` and `.s`), `fields.txt` (the field
  writers' test words, taken from real links) and `check.sh`.

## The commands

```
make                  build ./minild
./minild -h FILE      the ELF header (also -S: section headers, -s: symbols)
./minild -m FILE.o... the link map: each global symbol and its address
./minild -o NAME [-t] FILE.o...
                      link into NAME.text.bin and NAME.data.bin;
                      -t prints each relocation entry as it is applied
make test-elf         (and test-resolve, test-fields, test-relocs,
                      test-run) one checkpoint's tests
make test             all of them
make clean            remove ./minild and build/
```

The tests build the programs in `tests/` with the course's compiler and
`-mno-relax`, and link them with
`riscv64-unknown-elf-gcc -nostdlib -T link.ld -Wl,--no-relax`, as Part 17
did with relaxation off. Every test runs under `timeout`. `./minild` is
built with AddressSanitizer and UBSan, as in Part 14.

`make test-run` runs each linked program with your emulator from Part 17,
`../emu/emu` unless you say otherwise: `make test EMU=path/to/emu`, or a
line `EMU = path/to/emu` in a file `config.mk` here.

## What minild does not do

It knows only the course's map (no linker script is read), never relaxes
(so compare it with `ld --no-relax`), does not merge equal strings from
different files (the tests avoid them), and does not take COMMON symbols
(gcc's default, `-fno-common`, makes none). It handles the relocation
types that gcc and the assembler emit for these programs; any other type
stops the link with a message.
