# Switches → Systems: labs

These are the files you work on from Part 12 of the course on: one folder per
chapter, each with starter code, a `Makefile` and tests. The course pages tell
you which folder a chapter uses and what to do in it.

## 1. Set up your computer (once)

The labs run on Ubuntu 24.04, on any of these:

- **Windows:** WSL2. In PowerShell: `wsl --install -d Ubuntu-24.04`
  (a bare `wsl --install` now gives a newer release).
- **macOS:** a Linux virtual machine, such as UTM with Ubuntu Server 24.04.
- **Linux:** Ubuntu 24.04 itself.

Then, in the Ubuntu terminal, install the tools and check them. The course's
setup chapter shows `setup/install.sh` in full, so you can read it before you
run it:

```
bash setup/install.sh
bash setup/check.sh
```

`check.sh` prints `OK` or `FAIL` for each tool and ends with
`Passed: … Failed: 0` when everything works.

## 2. Get the labs

Clone this repository into your home folder, inside Ubuntu (not into a
Windows folder such as `/mnt/c/…`):

```
cd ~
git clone <the URL shown on the course page> labs
cd labs
```

If you already have the setup scripts from the course page, clone first and
run `bash setup/install.sh` from here.

## 3. Work on a lab

Each chapter's folder works the same way:

```
cd ~/labs/<folder>
make          # build
make test     # build the tests and run them
make clean    # remove everything make built
```

- A new lab's `make test` usually fails: the tests check the part you write.
  When you have finished the chapter's task, `make test` passes.
- Tests are built with AddressSanitizer and UndefinedBehaviorSanitizer where
  the lab says so, so a memory bug stops the test with a report instead of
  passing by luck.
- Projects that grow over several chapters keep one folder: `emu/` for Part 16
  and `bare-metal/` for Part 17. The emulator grows twice more: Part 19 adds
  `trap.c` (traps and CSRs), and Part 21 adds `user.c` (U-mode and PMP) and
  the `-u` flag that turns them on. Its README lists every checkpoint.
- Two newer projects: `kernel-project/` (Part 21, a two-task kernel in C
  that runs on your emulator with `./emu -u`; `make test-user`, `make test-syscall`,
  `make test-tasks`) and `page-walker-project/` (Part 22, the Sv32 page-table
  walk in plain C; `make test-walk`, `make test-faults`, `make test-generated`).
  In both, `make test` runs every checkpoint.
- Parts 36 and 37 build your own translators: `assembler/` (your assembler,
  `s2as`) and `compiler/` (your compiler, `s2cc`). `translators-project/`
  runs them in a chain with your emulator. Its `config.mk` names the three
  programs; to try others for one run, name them on the command line:
  `make test S2CC=… S2AS=… EMU=…`.
- Commit your work with git as you go (`git add`, `git commit`). To see what
  you changed in a lab, run `git diff` in its folder.

## 4. Rust labs (Part 24 on)

Part 24 adds Rust. Install it once, from this folder, then open a new
terminal (the install adds Rust to your PATH for new terminals only) and
check it:

```
bash setup/install-rust.sh
# open a new terminal, then:
cd ~/labs
bash setup/check-rust.sh
```

`install-rust.sh` puts the course's pinned Rust in your home folder
(`~/.rustup` and `~/.cargo`), with Miri for Part 25; only apt needs sudo.
`check-rust.sh` ends with `Passed: … Failed: 0` when everything works.

A Rust lab works like the others: `make`, `make test` and `make clean` run
cargo for you (`cargo build`, `cargo test`, `cargo clean`), so you can also
type the cargo commands yourself. Each Rust lab has a `rust-toolchain.toml`
that names the course's Rust version, and a `Cargo.lock`; keep both.
Cargo builds into the lab's `target/` folder, which git ignores.

## 5. xv6 labs (Part 32 on)

Parts 32-34 work inside xv6, a small teaching kernel for 64-bit RISC-V,
which runs in the QEMU emulator. Install QEMU and its tools once, from this
folder, then check them:

```
bash setup/install-xv6.sh
bash setup/check-xv6.sh
```

`install-xv6.sh` installs `qemu-system-misc`, `gdb-multiarch`, `bc` and
`python3` with apt (sudo), and adds one line to your `~/.gdbinit` so that
gdb may run the `.gdbinit` files in your lab folders. `check-xv6.sh` builds a
copy of `xv6-run/` and boots it to xv6's `$ ` prompt; it ends with
`Passed: … Failed: 0` when everything works.

Each xv6 lab folder is a whole xv6 tree (with xv6's MIT `LICENSE`), and each
starts from the same unchanged xv6, never from your previous lab:

```
cd ~/labs/<folder>
make qemu     # build xv6 and boot it; type commands at its $ prompt
              # quit with Ctrl-A, then x (QEMU prints "QEMU: Terminated")
make test     # build, boot xv6 in QEMU, type the test programs, check them
make clean    # remove everything make built
```

- `make test` starts QEMU itself, as many times as its checks need, and
  prints one `PASS` or `FAIL` line per check. Everything xv6 printed is in
  `xv6.out`: read it when a check fails.
- `make test-<checkpoint>` runs one checkpoint; the chapter names them.
- `xv6-run/` has no tests: it is the plain xv6 the first xv6 chapter boots.

## 6. Checking your work on the course page

Many chapters ask you to paste the output of a command into the page. The
page checks it in your browser: nothing is uploaded.

## 7. License

The labs are under the MIT license (`LICENSE` in this folder): you may use,
change and share them, keeping the copyright notice. A folder with its own
license file keeps that license: each xv6 lab folder is xv6-riscv's code under
xv6's MIT license (`LICENSE`, or `LICENSE-xv6` where only some files come
from xv6), and `cow-project/user/cowtest.c` is MIT's test program under the
same license, as its header says.
