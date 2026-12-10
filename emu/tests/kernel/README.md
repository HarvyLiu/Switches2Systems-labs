# Kernel test images (Part 21)

Made by `node scripts/make-images.mjs` from the programs in `scripts/images/kernel/` of the course repo. Do not edit these files by hand.

They are images like the ones in `../traps/` (see `../traps/README.md`): `<name>.text.bin` loads at `0x00010000`, `<name>.data.bin` at `0x00020000`, the program starts with PC = `0x00010000` and sp = `0x00080000`, and the timer is on. They use what kernel-project adds, U-mode and PMP, so run them with `./emu -u`. With `-u` the machine has U-mode (misa = `0x40101100`), `mret` leaves MPP = U, and the 16 PMP entries check every access below M-mode. Without `-u` it is the machine of Part 19, so the images in `tests/` and `tests/traps/` still pass.

The images with "yes" under Kernel are built with the course kernel, `scripts/images/kernel/lib/kernel.s`, in front of their own code: the kernel runs in M-mode and the image's tasks in U-mode.

The expected results come from the course's browser simulator, with U-mode, PMP and the timer:

- `<name>.dump`: `pc`, `x0` to `x31` and the eight CSRs as in `../traps/`, then `priv` (the privilege level: 0 for U, 3 for M), `pmpcfg0` to `pmpcfg3` and `pmpaddr0` to `pmpaddr15`, in the same format (`priv = 0x%08x`). The checker compares these lines only for images whose expected dump has them.
- `<name>.out`: what the program printed on the console (empty if nothing).
- `<name>.dis`: the course's disassembly, for reading. No checkpoint compares it.

`make check-user`, `check-pmp` and `check-kernel` run the images whose Covers column has that name, each with `-u`. `images.txt` lists them for the lab's `check/run.sh`, and `images.json` adds the simulator's message for each stop.

| Image | Covers | Kernel | Text bytes | Data bytes | Steps | Stops | What it tests |
|---|---|---|---|---|---|---|---|
| `kernel-bad-task` | kernel | yes | 1268 | 1536 | 4532 | exited, code 0 | a task that stores to the kernel's memory is killed |
| `kernel-syscall` | kernel | yes | 1312 | 1024 | 3325 | exited, code 0 | system calls 1 to 4, and five buffers or numbers the kernel refuses |
| `kernel-two-tasks` | kernel | yes | 1188 | 1280 | 4195 | exited, code 0 | two tasks, round robin on the timer |
| `pmp-locked` | pmp | no | 312 | 48 | 89 | exited, code 0 | locked entries: M-mode checked, writes ignored, WARL configs |
| `pmp-mprv` | pmp | no | 304 | 44 | 96 | exited, code 0 | MPRV: M-mode loads and stores checked as U-mode's |
| `pmp-napot` | pmp | no | 324 | 128 | 117 | exited, code 0 | NAPOT and NA4 regions, and the lowest entry wins |
| `pmp-tor` | pmp | no | 312 | 72 | 137 | exited, code 0 | TOR regions: inside works, every edge outside faults |
| `user-csr` | user | no | 212 | 48 | 111 | exited, code 0 | CSRs, mret and wfi in U-mode are illegal (cause 2) |
| `user-enter` | user | no | 172 | 0 | 51 | exited, code 0 | mret into U-mode, ecalls from U-mode (8) and M-mode (11) |
| `user-mstatus` | user | no | 256 | 0 | 64 | exited, code 0 | misa, the CSRs that read 0, MPP WARL, MPRV and TW |
| `user-nopmp` | pmp | no | 88 | 4 | 21 | exited, code 0 | no PMP entry: the first U-mode fetch faults (cause 1) |
| `user-timer` | user | no | 220 | 0 | 184 | exited, code 0 | an M-mode timer interrupt is taken in U-mode with MIE = 0 |
