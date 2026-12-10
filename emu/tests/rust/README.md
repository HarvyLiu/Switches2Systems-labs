# Rust images (Part 25)

Made by `node scripts/make-images.mjs --rust` from the cargo package in `scripts/images/rust/` of the course repo. Do not edit these files by hand.

They are images like the ones in `tests/` (see `../README.md`): `<name>.text.bin` loads at `0x00010000`, `<name>.data.bin` at `0x00020000`, and the program starts with PC = `0x00010000` and sp = `0x00080000`. They need nothing past Part 17: the console, the keyboard, the screen and EXIT. Each one was built with the Part 17 `start.s` and `link.ld`: the Rust programs with `cargo build --release` for the target `riscv32im-unknown-none-elf` and the pinned Rust of `labs/setup/install-rust.sh`, the C ones with the Part 17 gcc flags. Both then go through the two `objcopy` lines of `labs/bare-metal/Makefile`.

The expected results come from the course's browser simulator, run on exactly these bytes:

- `<name>.dump`: `pc` and `x0` to `x31`, as in `../README.md`.
- `<name>.out`: what the program printed on the console (empty if nothing).
- `<name>.dis`: the course's disassembly of the text, for reading.
- `<name>.screen.bin`: the framebuffer at the end, only for programs that draw.

An image that is still running at the step limit (2,000,000 steps) has the dump of where it was then. No lab checkpoint runs these images; `images.txt` lists them in the same format as `../images.txt`, with `-` for the checkpoint.

| Image | Language | Text bytes | Data bytes | Steps | Stops | What it is |
|---|---|---|---|---|---|---|
| `hello` | Rust | 232 | 0 | 54 | exited, code 0 | Hello from no_std Rust |
| `panic-exit` | Rust | 2648 | 296 | 113 | exited, code 101 | A panic with the course's handler: exit code 101 |
| `panic-loop` | Rust | 2588 | 296 | 2000000 | still running at the step limit | A panic whose handler only loops |
| `sort-c` | C | 288 | 64 | 67571 | exited, code 0, screen | The Part 8 sort in freestanding C |
| `sort-rust` | Rust | 1656 | 64 | 34625 | exited, code 0, screen | The Part 8 sort in no_std Rust |
