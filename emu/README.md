# Part 16: a RISC-V emulator in C

In this folder you write an emulator: a C program that does what a RISC-V
CPU does, one instruction at a time. It runs the same program images as the
course's browser simulator, and it is checked against it. You build it over
the five chapters of Part 16, one checkpoint per chapter, and in Part 17 it
runs C programs you compile yourself.

## Build and run

```
make                  # builds ./emu and the checker
make check-decode     # checkpoint 1; the others are below
grep -n TODO *.c      # what is left to write
```

`./emu` is always built with AddressSanitizer and UBSan. If your code
overflows a signed number or reads past the end of an array, it stops with a
report that names the line, instead of giving a wrong answer quietly.

## The files

| File | What is in it |
|---|---|
| `cpu.h` | The memory map and `Cpu`, the struct that holds the whole machine: registers, PC, RAM, screen |
| `decode.h`, `decode.c` | Taking a word apart: fields, immediates, which instruction it is |
| `disasm.c` | Printing a word as assembly |
| `load.c` | Reading the image files into RAM; resetting the CPU |
| `mem.c` | Every memory access: RAM, the screen, the devices, and faults |
| `exec.c` | Running one instruction (`step`) and a whole program (`run`) |
| `main.c` | The command line, the register dump, the screen file |
| `trap.c` | Part 19: the CSRs, traps, interrupts, the timer and `wfi`. It is not in the build until you add it to `SRCS` |
| `user.c` | Part 21: U-mode, the CSR privilege check and PMP, for `./emu -u`. It is not in the build until you add it to `SRCS`, after `trap.c` |
| `elf.c` | Part 35: a loader for ELF files, for `./emu NAME.elf`. It is not in the build until you add it to `SRCS`, after `user.c` |
| `endian.c` | A small program on its own: one word seen as four bytes, with a union (`make endian`) |
| `tests/` | The course's test images and their expected results. Do not edit them. |
| `check/` | The checker that `make check-...` runs. You do not need to change it. |

Every `TODO` says which checkpoint it belongs to: `TODO decode`,
`TODO alu`, `TODO control`, `TODO memory`, `TODO devices`,
`TODO exit (Part 17)`, in trap.c `TODO csr`, `TODO traps` or `TODO timer`,
in user.c `TODO user` or `TODO pmp`, or in elf.c `TODO elf`.

## The checkpoints

| Command | Chapter | What you write | What it checks |
|---|---|---|---|
| `make check-decode` | Emulator, Part 1: Fetch and Decode | `read_file` (load.c), `ram_word` (mem.c), the fields and immediates and `identify` (decode.c), `disassemble` (disasm.c) | `./emu -d` on every test image, against the course's disassembly |
| `make check-alu` | Emulator, Part 2: Arithmetic Without Undefined Behavior | `cpu_reset` (load.c), the arithmetic, logic and shift cases and x0 (exec.c), `print_registers` (main.c) | the register dumps of `alu` and `shifts` |
| `make check-control` | Emulator, Part 3: Branches and Jumps | the branch, `jal` and `jalr` cases (exec.c) | `decode-sum`, `branches`, `loop`, `calls` |
| `make check-memory` | Emulator, Part 4: Memory and the M Extension | `read_le`, `write_le` (mem.c), the load, store and M-extension cases (exec.c) | `loadstore`, `mul`, `div`, `recursion`, `decode-formats` |
| `make check-devices` | Project: Your Sort on Your Emulator | the console, screen and keyboard registers and the faults (mem.c), `write_screen` (main.c) | `console`, `screen`, `sort` and the `fault-...` images: how each run stops, the registers, the console and the screen |
| `make check-exit` | Part 17 | the exit device (mem.c) | `exit`, `fault-exit-byte` |
| `make check-csr` | Project: Teach Your Emulator to Trap (Part 19) | the CSR instructions (trap.c) | the `csr-...` images in `tests/traps` |
| `make check-traps` | Part 19 | traps, `ecall`, `ebreak` and `mret` (trap.c), and the faults as exceptions (mem.c, exec.c) | the `trap-...` images |
| `make check-timer` | Part 19 | the counters, the timer, its interrupt and `wfi` (trap.c, mem.c, exec.c) | the `timer-...` images |
| `make check-user` | Project: A Two-Task Kernel on Your Emulator (Part 21) | the privilege level, `mret` and traps, the CSR check and the new CSRs (user.c, and the calls into it) | the `user-...` images in `tests/kernel`, with `-u` |
| `make check-pmp` | Part 21 | PMP: its CSRs' rules and `pmp_check` (user.c, mem.c) | the `pmp-...` images and `user-nopmp` |
| `make check-kernel` | Part 21 | nothing new: the course kernel runs on what the two before it check | the `kernel-...` images: system calls, two tasks, a task that is killed |
| `make check-elf` | The Loader and the Entry Point (Part 35) | `load` (elf.c), and in main.c the call to `load_elf` for a name that ends in `.elf` and the PC at the entry point | the 26 files in `tests/elf`: five run as their two image files do, 21 broken ones are refused with exit status 2 |
| `make test` | | everything | every checkpoint in order; it stops at the first one that fails. The three Part 19 checkpoints are in it once `trap.c` is in `SRCS`, the three Part 21 ones once `user.c` is in too, and `check-elf` last once `elf.c` is in |

A checkpoint prints `PASS` or `FAIL` for each image, and for the first few
failures it explains the first difference and the command to try it
yourself, for example:

```
./emu -r tests/alu.text.bin tests/alu.data.bin
```

## The command line

```
./emu [-d] [-r] [-u] [-n STEPS] NAME.text.bin [NAME.data.bin [SCREEN.bin]]
./emu [-d] [-r] [-u] [-n STEPS] NAME.elf [SCREEN.bin]
```

- `-d` prints the disassembly of the text, one line per word, and stops.
- `-r` prints the register dump when the program stops.
- `-n STEPS` stops a program that is still running after STEPS
  instructions (the default is 100000000).
- `SCREEN.bin`, if you name it, is where the screen is written when the
  program stops.
- `-u` (Part 21, once you add it): the machine has U-mode and PMP. Without
  it, the machine is the one of Part 19.
- `NAME.elf` (Part 35, once you add it): a first file name that ends in
  `.elf` is one ELF executable, loaded by `elf.c`; a screen file may follow
  it. The PC starts at the file's entry point, `e_entry`.

What the program prints on the console goes to standard output. When the
program faults, the reason goes to standard error, starting with
`emu: fault:`. The exit status is 0 when the program finished, the exit
code the program stored to EXIT (Part 17), 1 after a fault, `ecall`,
`ebreak` or the step limit, and 2 when the image could not be loaded (in
Part 35, also when an ELF file is refused).

## Program images

An image is two raw files, with no header:

- `NAME.text.bin`: the code, loaded at `0x00010000`.
- `NAME.data.bin`: the bytes that belong at `0x00020000`. It may be empty.

The emulator starts with every register 0 except sp (x2), which is
`0x00080000`, and the PC at `0x00010000`. The program has finished when the
PC reaches `0x00010000` plus the size of the text file. You get images from
the course's test images in `tests/`, from the export button of the browser
simulator, and, in Part 17, from your own C programs.

## Memory map

The same as the browser simulator's:

| Address | What is there |
|---|---|
| `0x00000000` to `0x0007ffff` | RAM, 512 KiB. The text starts at `0x00010000`, the data at `0x00020000`. |
| `0xffff0000` | CONSOLE_OUT: store a byte to print it. It cannot be read. |
| `0xffff0004` | KEY_STATUS: 1 if a key is waiting. This emulator has no keyboard, so it reads 0. |
| `0xffff0008` | KEY_DATA: the waiting key. Reads 0 here. |
| `0xffff000c` | EXIT (Part 17): store a word with `sw` to stop; the word is the exit code. |
| `0xffff8000` to `0xffff8fff` | The screen: 32 x 32 pixels, one `0x00RRGGBB` word each, row by row. |

These stop the program with a fault, as in the browser: a load or store
whose address is not a multiple of its size, an access outside RAM and the
devices, a store into the text, a jump outside the text, a word that is not
an RV32IM instruction, a load from CONSOLE_OUT or EXIT, a store to the
keyboard registers, and a byte or halfword store to EXIT. A fault stops the
program before the instruction runs, so the register dump shows the PC on
the instruction that faulted.

## The register dump

`-r` prints the PC, then the 32 registers, one per line:

```
pc = 0x00010040
x0 = 0x00000000
x1 = 0x00000000
...
x31 = 0x00000000
```

You can also paste a dump into the course pages, which run the same image
in the browser and show which registers differ.

In Part 19, `print_csrs` (trap.c) adds eight CSR lines after x31, in the
same format: `mstatus`, `mie`, `mip`, `mtvec`, `mscratch`, `mepc`,
`mcause` and `mtval`. The checker compares them only for the trap images,
whose expected dumps have them, so the older images still pass.

In Part 21, with `-u`, it adds 21 more: `priv` (the privilege level, 0 for
U and 3 for M), `pmpcfg0` to `pmpcfg3` and `pmpaddr0` to `pmpaddr15`. Only
the kernel images' expected dumps have them.

## Part 19: traps

The trap images in `tests/traps` (see its README) follow the browser
simulator's rules:

- Traps happen only while `mtvec` is not 0. With `mtvec` = 0 every fault
  stops the program as above, and `ecall` and `ebreak` stop it too.
- The timer is the course's own device: MTIME_LO and MTIME_HI at
  `0xffff0010` and `0xffff0014`, MTIMECMP_LO and MTIMECMP_HI at
  `0xffff0018` and `0xffff001c`, whole words only. `mtime` goes up by one
  every step (an instruction or a trap entry), and `mtimecmp` starts as all
  ones. Real machines put their timer elsewhere.
- The timer interrupt is the only one: this emulator has no keyboard.

## Part 21: U-mode and PMP

The kernel images in `tests/kernel` (see its README) run with `./emu -u`,
and follow the browser simulator's rules for a machine with U-mode:

- misa is `0x40101100`: the letters I, M and U. `mstatus` still reads
  `0x1800` at reset (MPP = M), and every `mret` leaves MPP = U.
- Every CSR is an M-mode one, so a CSR instruction in U-mode is an illegal
  instruction, and so are `mret` and `wfi` there. An `ecall` from U-mode is
  cause 8.
- PMP has 16 entries with a 4-byte grain. Once U-mode exists, an access
  from U-mode that no entry allows fails, even with every entry off.
  Locked entries bind M-mode too.
- The checks of one access come in this order: misaligned, then PMP, then
  the memory map above.
- Some images start with the course kernel, `lib/kernel.s` in
  `scripts/images/kernel` of the course repo: its tasks print through
  system calls and share the CPU on the timer.

## The screen

`./emu tests/sort.text.bin tests/sort.data.bin sort.screen.bin` writes the
screen to `sort.screen.bin`: 4096 bytes, the 32 x 32 little-endian words
exactly as they were in memory. Open it in the course's image viewer, in
framebuffer mode, to see it. The file stays on your computer: the viewer
reads it in your browser.

## Part 35: ELF files

The files in `tests/elf` (see its README) are ELF executables made by the
course's cross-compiler and linker, some of them broken on purpose:

- A PT_LOAD segment is `p_filesz` bytes of the file, from `p_offset`,
  copied to `p_vaddr`, then zeros up to `p_memsz` bytes. Other program
  headers are not loaded.
- The course machine takes exactly one executable segment, at
  `0x00010000`: it is the text, and its end is where the program finishes,
  as the end of `NAME.text.bin` is for the two image files.
- A file that is refused prints why on standard error, runs nothing, and
  exits with status 2.
