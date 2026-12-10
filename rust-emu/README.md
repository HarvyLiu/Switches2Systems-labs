# Capstone: your RISC-V emulator in Rust

In this folder you port your Part 16 emulator from C to Rust, then run the
Part 8 sort, written in assembly, in C and in Rust, on it. The emulator
runs the same images as the browser machine and the C emulator, and it is
checked by the C lab's own checker, unchanged.

This lab needs the C lab, `labs/emu`, next to it: its test images, its
expected results and `check/run.sh` are used as they are. It also needs the
course's Rust with the target `riscv32im-unknown-none-elf` (rust-no-std)
and the RISC-V gcc of Part 17.

## Build and run

```
make                  # builds target/debug/emu and the checker
make check-decode     # checkpoint 1; the others are below
grep -n 'todo!' src/*.rs sorts/rust/src/main.rs   # what is left to write
```

## The files

| File | What is in it |
|---|---|
| `src/decode.rs` | `Inst` and the kinds of operation as enums; the fields and immediates; `decode` |
| `src/disasm.rs` | `disassemble`: an `Inst` as text, as `disasm.c` prints it |
| `src/machine.rs` | The memory map, `Stop`, `Machine` (registers, PC, RAM, screen, console), `fetch`, `load`, `store` |
| `src/exec.rs` | `step` (one instruction, one `match`) and `run` |
| `src/main.rs` | The C emulator's command line, plus `-s` (given) |
| `tests/checkpoints.rs` | `cargo test`: the C lab's images on your `Machine`, one test per checkpoint (given) |
| `sorts/` | Checkpoint 4: `c/sort.c` (given), `rust/` (a no_std crate: you write `insert`), the Part 17 `start.s` and `link.ld`, and `run.sh` |

## The checkpoints

| Command | What you write | What it checks |
|---|---|---|
| `make check-decode` | three immediates and the rest of `decode` (decode.rs), the rest of `disassemble` (disasm.rs) | `emu -d` on every test image (22) |
| `make check-execute` | the ALU, the register-immediate instructions, `jalr` and the branches (exec.rs) | `alu`, `shifts`, `branches`, `calls`, `decode-sum`, `loop` |
| `make check-devices` | loads, stores and the M extension (exec.rs), `write_le` and the rest of `load` and `store` (machine.rs) | the `memory`, `devices` and `exit` checkpoints of the C lab (16 images) |
| `make sorts` | `insert` in `sorts/rust/src/main.rs` | the three sorts on your emulator: exit status 0 and the screen of `tests/sort.screen.bin` |
| `make test` | | `cargo test`, then every checkpoint of the C checker, then `make sorts` |

`cargo test cp2` runs only checkpoint 2's test (cp1 and cp3 likewise).
