# Emulator test images

Made by `node scripts/make-images.mjs` from the programs in `scripts/images/` of the course repo. Do not edit these files by hand.

Each image is two raw little-endian files:

- `<name>.text.bin`: the code. Load it at `0x00010000`.
- `<name>.data.bin`: the bytes that belong at `0x00020000`. It may be empty.

Start with PC = `0x00010000` and sp (x2) = `0x00080000`, every other register 0. The program has finished when the PC reaches `0x00010000` plus the size of the text file. A word stored to EXIT (`0xFFFF000C`) also stops it (Part 17).

The expected results come from the course's browser simulator, run on exactly these bytes:

- `<name>.dump`: the registers at the end, in the format your emulator prints: `pc = 0x%08x`, then `x%d = 0x%08x` for x0 to x31.
- `<name>.out`: what the program printed on the console (empty if nothing).
- `<name>.dis`: the disassembly of the text, one line per word: the address and the word as 8 hex digits, then the instruction with x numbers and branch and jump targets as absolute hex, for example `00010000: 00a00293  addi x5, x0, 10`. A word that is not an RV32IM instruction shows as `unknown`.
- `<name>.screen.bin`: the 32 x 32 framebuffer at the end, 4096 bytes of little-endian `0x00RRGGBB` words, row by row (only for programs that draw).

A fault stops the program before the faulting instruction runs, so its dump shows the PC on that instruction. `images.json` lists the same facts as the table, with the simulator's message for each stop.

The lab checks the disassembly of every image in `make check-decode`, and runs each image in the checkpoint under "Runs in": `make check-alu`, `check-control`, `check-memory`, `check-devices` and, in Part 17, `check-exit`. `images.txt` lists the same facts in plain text for the lab's `check/run.sh`.

| Image | Covers | Runs in | Text bytes | Data bytes | Steps | Stops | What it tests |
|---|---|---|---|---|---|---|---|
| `alu` | alu | alu | 112 | 0 | 28 | done | RV32I arithmetic, logic and compares; wraparound |
| `branches` | control | control | 220 | 0 | 47 | done | every branch taken and not taken, signed and unsigned |
| `calls` | control | control | 160 | 0 | 43 | done | jal and jalr: calls, links, offsets, bit 0 cleared |
| `console` | devices | devices | 104 | 57 | 289 | done | a string and a decimal number on the console |
| `decode-formats` | decode | memory | 216 | 0 | 48 | done | every RV32IM instruction but ecall and ebreak |
| `decode-sum` | decode | control | 24 | 0 | 33 | done | a Part 6 loop: 1 + 2 + ... + 10 |
| `div` | m-ext | memory | 84 | 0 | 21 | done | div, divu, rem, remu: by zero and INT_MIN / -1 |
| `exit` | exit | exit | 68 | 9 | 53 | exited, code 42 | the exit device: exit code 42 |
| `fault-console-read` | faults | devices | 16 | 0 | 3 | fault | fault: a load from CONSOLE_OUT |
| `fault-exit-byte` | exit | exit | 16 | 0 | 3 | fault | fault: a byte store to EXIT |
| `fault-fetch` | faults | devices | 12 | 0 | 2 | fault | fault: a jump out of the text |
| `fault-illegal` | faults | devices | 12 | 0 | 1 | fault | fault: a word that is not an instruction |
| `fault-misaligned` | faults | devices | 20 | 0 | 3 | fault | fault: a misaligned lw |
| `fault-outside` | faults | devices | 12 | 0 | 2 | fault | fault: a store past the end of RAM |
| `fault-text-write` | faults | devices | 8 | 0 | 1 | fault | fault: a store into the text |
| `loadstore` | memory | memory | 136 | 28 | 34 | done | lb, lbu, lh, lhu, lw, sb, sh, sw; little-endian |
| `loop` | control | control | 84 | 0 | 529 | done | count-up, count-down and nested loops |
| `mul` | m-ext | memory | 80 | 0 | 20 | done | mul, mulh, mulhsu, mulhu |
| `recursion` | memory | memory | 156 | 0 | 4994 | done | recursive fact(10) and fib(12) on the stack |
| `screen` | devices | devices | 128 | 0 | 505 | done, screen | pixels on the 32 x 32 screen |
| `shifts` | alu | alu | 100 | 0 | 25 | done | all six shifts; amounts masked to 5 bits |
| `sort` | devices | devices | 424 | 64 | 66516 | done, screen | the Part 8 sort, Watch It Sort |
