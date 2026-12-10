# Trap test images (Part 19)

Made by `node scripts/make-images.mjs` from the programs in `scripts/images/traps/` of the course repo. Do not edit these files by hand.

They are images like the ones in `tests/` (see `../README.md`): `<name>.text.bin` loads at `0x00010000`, `<name>.data.bin` at `0x00020000`, and the program starts with PC = `0x00010000` and sp = `0x00080000`. They use what trap-project adds: the CSRs, traps, `ecall`, `ebreak`, `mret`, the timer and `wfi`. The timer is the course's own device: MTIME_LO and MTIME_HI at `0xFFFF0010` and `0xFFFF0014`, MTIMECMP_LO and MTIMECMP_HI at `0xFFFF0018` and `0xFFFF001C`. mtime goes up by one every step (an instruction or a trap entry), and mtimecmp starts as all ones.

The expected results come from the course's browser simulator, with its timer on:

- `<name>.dump`: `pc` and `x0` to `x31` as before, then one line for each of `mstatus`, `mie`, `mip`, `mtvec`, `mscratch`, `mepc`, `mcause` and `mtval`, in the same format (`mepc = 0x%08x`). The checker compares these CSRs only for images whose expected dump has them, so your dumps of the older images still match.
- `<name>.out`: what the program printed on the console (empty if nothing).
- `<name>.dis`: the course's disassembly, for reading. The CSR instructions show in their base form with the CSR's name, for example `csrrs x10, mcause, x0`. No checkpoint compares it.

With mtvec = 0, nothing traps: a fault stops the program before the faulting instruction runs, as in Part 16. `make check-csr`, `check-traps` and `check-timer` run the images whose Covers column has that name. `images.txt` lists them for the lab's `check/run.sh`, and `images.json` adds the simulator's message for each stop.

| Image | Covers | Text bytes | Data bytes | Steps | Stops | What it tests |
|---|---|---|---|---|---|---|
| `csr-readonly` | csr | 20 | 0 | 3 | fault | fault: csrw to the read-only mhartid |
| `csr-rw` | csr | 168 | 0 | 42 | done | the six CSR instructions, and which bits stick |
| `csr-unknown` | csr | 20 | 0 | 3 | fault | fault: csrr on a CSR the machine does not have |
| `timer-counters` | timer | 144 | 0 | 42 | done | mcycle and minstret: cycles, retired instructions, writes, the carry |
| `timer-mtime` | timer | 84 | 0 | 63 | done | mtime: 64 bits in two words, the carry, and the hi-lo-hi read |
| `timer-tick` | timer | 156 | 0 | 530 | done | the timer interrupt: 5 ticks, and the mtimecmp write order |
| `timer-wfi` | timer | 152 | 0 | 49 | done | wfi: fast-forward to mtimecmp, wake with MIE off, the re-check loop |
| `trap-bad-mtvec` | traps | 20 | 0 | 3 | fault | fault: mtvec points outside the program |
| `trap-ebreak` | traps | 68 | 0 | 26 | done | ebreak: a breakpoint trap, skipped |
| `trap-ecall` | traps | 176 | 3 | 78 | exited, code 7 | ecall: a tiny service handler, then exit 7 |
| `trap-illegal` | traps | 76 | 0 | 29 | done | illegal instructions: trap, then skip them |
| `trap-memory` | traps | 136 | 0 | 91 | done | loads, stores and a fetch that break the rules, trapped |
| `trap-misaligned` | traps | 72 | 0 | 18 | done | a misaligned jump traps on the jump, with a handler |
| `trap-mret` | traps | 76 | 0 | 18 | done | mret: MIE and MPIE through a trap, and mret as a jump |
