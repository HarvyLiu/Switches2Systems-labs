# kernel-project: a two-task kernel on your emulator (Part 21)

In Part 21 your emulator learned U-mode and PMP. Here you write the kernel
that uses them: a small M-mode program in C that runs up to three tasks in
U-mode, each shut in its own memory by PMP, answers their system calls on a
stack they cannot touch, and switches between them on every timer tick. It
runs on your own emulator, with `-u`.

| Checkpoint | You change (in `kernel.c`) | Check with |
|---|---|---|
| 1. User mode and PMP | `TODO (user)`: `napot()`, `task_init()`, `run()`, and the PMP and MPP lines of `kmain()` | `make test-user` |
| 2. One system call | `TODO (syscall)`: `user_range_ok()`, going back past the `ecall`, and `write` | `make test-syscall` |
| 3. Two tasks, round robin | `TODO (tasks)`: `set_timer()`, `next_task()`, the timer case of `trap()` and the timer lines of `kmain()` | `make test-tasks`, `make run` |

Each place says what to do in a comment that starts with `TODO`. The rest
is given: read it, because your code calls it and it calls yours.

## What is here

- `kernel.c`: the kernel. The three checkpoints are yours; `kill()`, the
  `puts` system call and `trap()`'s shape are given.
- `kernel.h`, `layout.h`: the devices, the CSR helpers (`csr_read(mcause)`,
  `csr_write(mscratch, v)`, ...), the saved frame and `struct task`, the
  process control block.
- `trap.s`: where every trap from a task arrives (`user_vec`), and the way
  back to a task (`trap_return`). It is assembly because no C may run before
  every register of the task is saved.
- `start.s`, `link.ld`: the startup code and the linker script, as in
  Part 17, for this lab's layout.
- `console.c`, `mem.c`: the kernel's own output, `halt()`, `kpanic()`, and
  the four functions gcc may call by itself.
- `ulib.h`: everything a task may use: the system calls and a way to print a
  whole line at once.
- The tasks: `user1.c` and `user2.c` print lines and take turns; `bad.c`
  misbehaves and should be killed.
- `tests/check.sh`: the tests, `tests/*.c`: the small tasks they run, and
  `tests/*.out`: what some of them should print, as the course's browser
  simulator printed it.

## The layout

The memory map is the course machine's (RAM from 0 to `0x7ffff`, the text
read-only at `0x00010000`, the devices at `0xffff0000`). Inside it, this
lab puts each task in two slots of its own, 4 KiB each, so one PMP entry of
mode NAPOT covers each slot:

```
0x00010000  the kernel's code        start.s first
0x00012000  task 1's code            one 4 KiB slot each
0x00013000  task 2's code
0x00014000  task 3's code
0x00020000  the kernel's data        a kernel stack per task, the boot stack
0x00030000  task 1's memory          its data, then its stack from the top
0x00031000  task 2's memory
0x00032000  task 3's memory
```

A program is the kernel plus up to three tasks. The Makefile links each
task into a slot by renaming its sections (`objcopy --prefix-alloc-sections`
turns `.text` into `.t1.text` for slot 1, and `link.ld` places `.t1.*`).
Every task is linked at its own addresses, so two tasks can never be the
same program at the same place. Part 22 changes that.

## The commands

```
make                  build every program into build/
make run              build/tasks (user1, user2 and bad) on your emulator
                      (another program: make run PROG=hello)
make dump             objdump -d and nm -n of build/tasks.elf (PROG=...)
make test-user        (and test-syscall, test-tasks) one checkpoint's tests
make test             all the tests
make clean            remove build/
```

Everything is cross-compiled with the course's pinned compiler, with this
lab's own architecture flag, which adds the CSR instructions:

```
riscv64-unknown-elf-gcc -march=rv32im_zicsr -mabi=ilp32 -ffreestanding -nostdlib ... -lgcc
```

The tasks are also compiled with `-fno-tree-loop-distribute-patterns`. A
task may only run code in its own slot, and that flag stops gcc from turning
one of its loops into a call to the kernel's `memset`.

## Your emulator

The programs need the Part 21 stage of your emulator (`labs/emu`, with
`user.c`): U-mode, PMP and the `-u` flag. The tests run each one like this:

```
EMU -u -r -n STEPS build/NAME.text.bin build/NAME.data.bin
```

and read the console and the register dump that `-r` prints after it. By
default the Makefile looks for `../emu/emu`. If yours is somewhere else,
say so on the command line:

```
make test EMU=../emu/emu
```

or once, in a file called `config.mk` in this folder:

```
EMU = ../emu/emu
```

## What the tests check

- **test-user** runs five one-task programs, `tests/probe-*.c`. Each does
  one thing a task may or may not do (read mstatus, store to its own code,
  to the kernel, to the console, read the next task's slot) and is killed
  for it. The kernel's `task N killed: mcause ..., mtval ...` line must be
  exactly the one in `tests/probe-*.out`.
- **test-syscall** runs `tests/hello.c`, which tries every system call and
  a few buffers that are not its own. Its console must equal
  `tests/hello.out`.
- **test-tasks** runs `build/tasks` and `build/hog`. How many steps your
  kernel takes decides exactly where the timer cuts in, so the order of the
  lines may differ from the course's kernel. The tests check what any round
  robin kernel must do: every line of each task, in order; the two tasks'
  lines mixed; task 3 told -1 and then killed; `kernel: all tasks are done`
  last; and, in the final register dump, `priv = 0x00000003` (the kernel
  stopped the machine in M-mode) and the two PMP entries in `pmpcfg0`. In
  `build/hog`, task 1 never gives the CPU back, so task 2 can only finish
  if the timer takes it away.
- **SLICE** in `kernel.h` is 1000 steps (mtime counts steps on the course
  machine). The course kernel in assembly uses 400. Both are course
  choices, and these tests pass with either.

When a test fails, the lines under the `FAIL` show what was expected, what
your run printed, and sometimes a guess at the cause. `make dump PROG=NAME`
shows where an address from a kill line or a `kernel panic` line points.

## Your own kernel

You may also write your own kernel from scratch, with the same layout and
system calls. The tests only run the programs and read what they print, so
they work for any kernel that keeps this lab's slots, its PMP entries (0 the
code, 1 the memory, both NAPOT), its `kill` line and its last line.
