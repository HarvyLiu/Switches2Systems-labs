#!/usr/bin/env bash
# Switches -> Systems: install the local toolchain used from Part 12 on.
# For Ubuntu 24.04 (WSL2 on Windows, a Linux VM on macOS, or native Linux).
#
#   bash install.sh
#
# Safe to run more than once: apt skips packages that are already installed.
set -euo pipefail

# What each package is for:
#   build-essential          gcc 13, make, the C library headers (libc6-dev)
#                            and binutils (as, ld, ar, nm, objdump)
#   gdb                      the debugger (Part 13)
#   git                      version control (Part 12)
#   ca-certificates          lets git clone over https
#   man-db manpages          the man command and its pages
#   manpages-dev             man pages for C functions, such as man 3 printf
#   valgrind                 leak checker (CS 61C Lab 2 warm-up, Part 14)
#   strace                   shows the system calls a program makes (Part 20)
#   gcc-riscv64-unknown-elf  RISC-V cross-compiler (Part 12 on; use rv32 flags)
#   file xxd                 identify files and show bytes in hex
#   nano                     a small terminal editor
PACKAGES=(
  build-essential
  gdb
  git
  ca-certificates
  man-db
  manpages
  manpages-dev
  valgrind
  strace
  gcc-riscv64-unknown-elf
  file
  xxd
  nano
)

say() { printf '\n==> %s\n' "$*"; }

# 1. Check that this is Ubuntu 24.04.
if [ -r /etc/os-release ]; then
  . /etc/os-release
else
  ID=unknown VERSION_ID=unknown
fi
if [ "${ID:-}" != "ubuntu" ] || [ "${VERSION_ID:-}" != "24.04" ]; then
  echo "Warning: this script is tested on Ubuntu 24.04; you have ${ID:-?} ${VERSION_ID:-?}." >&2
  echo "Continuing anyway. If it fails, see "If something goes wrong" in the setup chapter (Your Own Machine)." >&2
fi

# 2. Use sudo only when we are not already root.
if [ "$(id -u)" -eq 0 ]; then
  SUDO=""
elif command -v sudo >/dev/null 2>&1; then
  SUDO="sudo"
  say "sudo may ask for your Linux password (typing shows nothing; press Enter when done)."
else
  echo "Error: run this as root, or install sudo first." >&2
  exit 1
fi

# env passes DEBIAN_FRONTEND through sudo, so apt never stops to ask questions.
APT=($SUDO env DEBIAN_FRONTEND=noninteractive apt-get)

# 3. Refresh the package list, then install.
say "Updating the package list"
"${APT[@]}" update

say "Installing: ${PACKAGES[*]}"
"${APT[@]}" install -y "${PACKAGES[@]}"

# 4. Minimized images (such as the ubuntu:24.04 Docker image) drop man pages.
#    They also swap /usr/bin/man for a stub; the real one is kept as /usr/bin/man.REAL.
if [ -e /usr/bin/man.REAL ] || { [ -e /etc/dpkg/dpkg.cfg.d/excludes ] && grep -q '^path-exclude=/usr/share/man' /etc/dpkg/dpkg.cfg.d/excludes; }; then
  say "Note: this is a minimized Ubuntu image, so man pages were not installed."
  echo "    WSL and desktop Ubuntu are not minimized. On a minimized system, run: sudo unminimize"
fi

# 5. Rebuild the man page index (quietly; harmless if it fails).
if command -v mandb >/dev/null 2>&1; then
  $SUDO mandb -q >/dev/null 2>&1 || true
fi

# 6. Stop gdb from asking "Enable debuginfod for this session?" every time it starts.
#    (Debuginfod downloads debug info for system libraries; the course does not need it.)
GDBINIT="$HOME/.gdbinit"
if ! grep -qs '^set debuginfod enabled off' "$GDBINIT"; then
  echo 'set debuginfod enabled off' >> "$GDBINIT"
  say "Added 'set debuginfod enabled off' to $GDBINIT"
fi

say "Done. Now run: bash check.sh"
