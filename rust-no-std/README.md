# rust-no-std: Rust with no operating system (Part 25)

In Part 17 you ran C with no operating system on your own emulator. Here
you do the same with Rust: no standard library (`#![no_std]`), only
`core`, built by cargo for the course machine and started by your Part 17
`start.s`, placed by your Part 17 `link.ld`.

| Checkpoint | You change | Check with |
|---|---|---|
| 1 | `src/lib.rs`, `put_str`: every byte must reach the console register | `make run`, `make test` |
| 2 | `src/lib.rs`, the panic handler: the course's rule for a panic | `make run PROG=oops`, `make test` |

Each one is a comment that starts with `TODO`.

## What is here

- `src/lib.rs`: what both programs share: the start code (`start.s`,
  pulled in with `global_asm!`), `put_str` and the panic handler.
- `src/bin/hello.rs`: prints two lines; `main` returns 7.
- `src/bin/oops.rs`: reads one past the end of an array, so it panics.
- `.cargo/config.toml`: build for `riscv32im-unknown-none-elf` and link
  with `link.ld`.
- `rust-toolchain.toml`: the course's Rust, with that target.
- `link.ld`, `start.s`: the finished Part 17 files. `make part17` copies
  your own from `../bare-metal` over them, and `make test` says whether
  they are the same.
- `tests/check.sh`: the checks; `tests/*.out`: what `hello` and `oops`
  should print.

## The commands

```
make                  build both programs and their image files (cargo build --release)
make run              run hello on your emulator (make run PROG=oops)
make dump             objdump -d and nm -n of hello (make dump PROG=oops)
make debug            the debug build (cargo build), to compare with release
make part17           copy link.ld and start.s from ../bare-metal (or BARE=path)
make test             the checks
make clean            remove what cargo built and the image files
```

The checks run your emulator as `$(EMU) NAME.text.bin NAME.data.bin`.
`EMU` is `../emu/emu` unless you say otherwise: `make test EMU=path`, or a
line such as `EMU = ../emu/emu` in a file called `config.mk` here.
