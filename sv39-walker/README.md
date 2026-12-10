# sv39-walker: an Sv39 page-table walker in C (Part 32)

In Part 22 you wrote `sv32_walk`: two levels, 4-byte PTEs, 32-bit
addresses. xv6 runs on RV64 with Sv39, and the spec says its walk is the
same one "except LEVELS equals 3 and PTESIZE equals 8". Here you prove it in
code: `sv39_walk` gets a 64-bit virtual address, walks three levels of
8-byte PTEs the way the MMU does, and answers the physical address or the
exact fault. The last tests run your walk on page tables dumped from the
real xv6 kernel.

| Checkpoint | You change (in `walk.c`) | Check with |
|---|---|---|
| 1. The walk | `TODO (walk)`: Bare, the canonical check, three levels, 4 KiB pages, 2 MiB megapages, 1 GiB gigapages | `make test-walk` |
| 2. Every fault | `TODO (faults)`: steps 2 to 9, with Sv39's new ones (bits 63:54, misaligned gigapages) | `make test-faults` |
| 3. xv6's own tables | nothing new: your walk on PTEs from xv6's kernel and from its first process | `make test-xv6` |

**A good start:** copy the body of your own `sv32_walk` from Part 22's
`walk.c` into `sv39_walk`, then change what Sv39 changes. This lab ships
only Part 22's harness (widened to 64 bits), not a walker.

## What is here

- `walk.c`: your walk. It starts as one function that fails every access.
- `walk.h`: `struct walk_in` (satp, the privilege, SUM, MXR, the A/D
  scheme), the PTE bits, and the three functions the harness gives you:
  `pte_read`, `pte_write` and `walk_fault`. They are Part 22's, with a PTE
  of 64 bits.
- `harness.c`: reads a test file, runs each access through `sv39_walk`, and
  prints a line for it, or compares the lines with the expected ones.
- `tests/walk/`, `tests/faults/`: small hand-made cases. Each line of a
  `.sv39` file has a comment that says what it is for.
- `tests/xv6/`: the page tables of xv6-riscv (MIT license, by Frans
  Kaashoek, Robert Morris and Russ Cox, MIT), dumped with gdb from the
  kernel running under QEMU 8.2.2 with one hart: the kernel's table just
  after `kvminithart()` turned paging on (`kernel/main.c:22`), and the user
  table of the first process, `init`, at its first system call. QEMU's own
  `info mem` from the same run agrees with every translation in the `.out`
  files.
- `tests/check.sh`: the tests.

## What changes from Sv32

| | Sv32 (Part 22) | Sv39 (here) |
|---|---|---|
| satp | MODE bit 31 (1 = Sv32), PPN bits 21:0 | MODE bits 63:60 (8 = Sv39), ASID 59:44, PPN bits 43:0 |
| VA | 32 bits: VPN[1] 31:22, VPN[0] 21:12 | 64 bits, of which 39 are used: VPN[2] 38:30, VPN[1] 29:21, VPN[0] 20:12 |
| bits above the VPN | none | bits 63:39 must all equal bit 38, or a page fault (before any PTE is read: the tests call it step 0) |
| PTE | 4 bytes, PPN bits 31:10 (22 bits) | 8 bytes, PPN bits 53:10 (44 bits); bits 63:54 must be 0 |
| entries per table | 1024 | 512 (a table is still one 4 KiB page) |
| levels | 2 | 3 |
| PA | 34 bits | 56 bits |
| superpages | 4 MiB megapage (level 1) | 2 MiB megapage (level 1), 1 GiB gigapage (level 2) |

Everything else (V, R, W, X, U, G, A, D, the steps and their faults) is as
in Part 22. The spec: RISC-V privileged spec v20260120, sections 11.1.3.2
(the walk) and 11.1.4.1 (Sv39).

## The commands

```
make                  build ./walker
make run FILE=tests/xv6/trampoline.sv39
                      print the lines your walk gives for one file
make test-walk        (and test-faults, test-xv6) one checkpoint's tests
make test             all of them
make clean            remove ./walker
```

`./walker` is a native program, built with `-std=c17` and with
AddressSanitizer and UBSan, as in Part 14. Every test runs under `timeout`,
so a walk that never ends fails instead of hanging. With the reference walk,
`make test` takes under a second (build and tests, measured in the course's
Docker image on WSL2 with 2 CPUs).

## The files

A test file, `NAME.sv39`, is text; `#` starts a comment and every number is
hex without `0x`:

```
sv39 1                              the format's version
satp 8000000000087fff               MODE 8, ASID 0, the root table at PPN 0x87fff
mode S sum 0 mxr 0 ad hw            U- or S-mode, SUM, MXR, and the A/D scheme (hw or svade)
ram 00000080000000 00000008000000   the memory the tables may be in (a PTE read outside fails)
dword 00000087fff7f8 0000000021fe6c01
                                    one 8-byte PTE (14 digits of address); others read 0
access X 0000003ffffff000           a load (R), a store (W) or a fetch (X) at this VA
```

For each access the harness prints one line, and `NAME.out` holds the lines
the course's Sv39 walker gives:

```
R 0000000000001010 ok 00000080011010 L0             a leaf at level 0
R 0000000080212345 ok 00000080212345 L1 mega        a 2 MiB megapage
R 0000000040000000 ok 00000080000000 L2 giga        a 1 GiB gigapage
R 0000000000001234 ok 00000000001234 bare           satp MODE 0
R 0000000000000000 ok 00000080010000 L0 ad 00000080004000 0000000020004007>0000000020004047
                                                    and the PTE written back: where, old>new
R 0000004000000000 fault 13 step0 noncanonical      the cause, the step, the reason
```

You do not print these lines yourself. The harness works out the level from
how many PTEs your walk read through `pte_read`, the `ad` part from your
`pte_write`, and the step and reason from your `walk_fault`. The cause, the
PA, the step, the level and the PTE write are graded. If only the reason
word differs, the test still passes, with a note.

Under `ad hw` the PTEs your walk writes back stay in memory, so a later
access in the same file sees them, as on real hardware.
