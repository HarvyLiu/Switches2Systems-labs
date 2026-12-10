# page-walker-project: a page-table walker in C (Part 22)

In Part 22 the browser machine translated every user address through Sv32
page tables. Here you write that translation yourself, in plain C on your
own computer: `sv32_walk` gets a virtual address, walks the tables the way
the MMU does, and answers the physical address or the exact fault. The
harness supplies the tables and the addresses, and checks every answer
against the course's own walker, the one the browser machine and the Part 22
widgets use.

| Checkpoint | You change (in `walk.c`) | Check with |
|---|---|---|
| 1. The walk | `TODO (walk)`: Bare, steps 1, 2, 4 and 10, megapages | `make test-walk` |
| 2. Every fault | `TODO (faults)`: steps 2, 3, 4, 5, 6, 8 and 9 | `make test-faults` |
| 3. Match the visualizer | nothing new: your walk on generated tables | `make test-generated` |

## What is here

- `walk.c`: your walk. It starts as one function that fails every access.
- `walk.h`: `struct walk_in` (satp, the privilege, SUM, MXR, the A/D
  scheme), the PTE bits, and the three functions the harness gives you:
  `pte_read`, `pte_write` and `walk_fault`.
- `harness.c`: reads a test file, runs each access through `sv32_walk`, and
  prints a line for it, or compares the lines with the expected ones.
- `tests/walk/`, `tests/faults/`: small hand-made cases. Each line of a
  `.sv32` file has a comment that says what it is for.
- `tests/generated/`: cases the course's generator drew at random from a
  seed, and `qemu-hw` and `qemu-svade`: the tables and accesses of a test
  the course ran on QEMU 8.2.2, whose page faults and final PTEs agree with
  these files.
- `tests/check.sh`: the tests.

## The walk

The RISC-V privileged spec describes the walk as numbered steps, in section
11.1.3.2 of v20260120 (the HTML edition's numbering, which the `stepN` in
the tests follows). In short, for Sv32 (two levels, 4 KiB pages, 4-byte
PTEs):

1. `a = satp.ppn * 4096`, `i = 1`.
2. Read the PTE at `a + va.vpn[i] * 4`. If that read fails: an access fault.
3. `V = 0`, or `W = 1` with `R = 0`, or a reserved bit set: a page fault.
4. A leaf has `R = 1` or `X = 1`. A pointer sends the walk down a level:
   `i = i - 1`, `a = pte.ppn * 4096`, back to step 2. Below level 0: a page
   fault.
5. A leaf at level 1 is a 4 MiB megapage, and its `PPN[0]` must be 0.
6. The `U` bit against the privilege and `SUM`. The spec's text names
   `MXR` here too; its effect is on what `R` and `X` allow, so this lab (and
   the course's walker) checks it in step 8.
7. Shadow stacks (Zicfiss), which this machine does not have.
8. `R`, `W` and `X` against the access: with `MXR` = 1, a load may also
   read a page that is only `X`.
9. `A = 0`, or `D = 0` on a store: either a page fault (Svade) or the walk
   sets them and stores the PTE back (`ad hw`, what QEMU's default CPU does).
10. The physical address.

A PPN has 22 bits, so a physical address has 34: `*pa` is a `uint64_t`,
and so is the address of a PTE. The page faults are 12 (fetch), 13 (load)
and 15 (store); the access faults 1, 5 and 7.

## The commands

```
make                  build ./walker
make run FILE=tests/walk/02-two-level.sv32
                      print the lines your walk gives for one file
make test-walk        (and test-faults, test-generated) one checkpoint's tests
make test             all of them
make clean            remove ./walker
```

`./walker` is a native program, built with `-std=c17` and with
AddressSanitizer and UBSan, as in Part 14. Every test runs under `timeout`,
so a walk that never ends fails instead of hanging.

## The files

A test file, `NAME.sv32`, is text; `#` starts a comment and every number is
hex without `0x`:

```
sv32 1                       the format's version
satp 80080002                MODE 1, ASID 0, the root table at PPN 0x80002
mode U sum 0 mxr 0 ad hw     U- or S-mode, SUM, MXR, and the A/D scheme (hw or svade)
ram 080000000 000010000      the memory the tables may be in (a PTE read outside fails)
word 080002004 20000c01      one word of memory (9 digits of address); others read 0
access R 00401000            a load (R), a store (W) or a fetch (X) at this VA
```

For each access the harness prints one line, and `NAME.out` holds the lines
the course's walker gives:

```
R 00401000 ok 080004000 L0                           a leaf at level 0
R 00804000 ok 080004000 L1 mega                      a megapage
R 00405000 ok 080007000 L0 ad 080003014 20001c17>20001c57    and the PTE written back
W 00402000 fault 15 step8 W                          the cause, the step, the reason
```

You do not print these lines yourself. The harness works out the level from
how many PTEs your walk read through `pte_read`, the `ad` part from your
`pte_write`, and the step and reason from your `walk_fault`. The cause, the
PA, the step, the level and the PTE write are graded. If only the reason
word differs, the test still passes, with a note.

Under `ad hw` the PTEs your walk writes back stay in memory, so a later
access in the same file sees them, as on real hardware.
