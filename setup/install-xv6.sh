#!/usr/bin/env bash
# Switches -> Systems: install what Parts 32-34 need to run xv6, a small
# teaching kernel for RISC-V. For Ubuntu 24.04 (WSL2 on Windows, a Linux VM
# on macOS, or native Linux), after install.sh.
#
#   bash install-xv6.sh
#
# What each package is for:
#   qemu-system-misc   QEMU's system emulators, among them qemu-system-riscv64,
#                      the RISC-V computer xv6 runs on (Ubuntu 24.04: QEMU 8.2.2)
#   gdb-multiarch      a gdb that understands RISC-V, to debug the kernel
#   bc                 a calculator; xv6's Makefile uses it to check QEMU's version
#   python3            runs the tests of the course's xv6 labs
# Nothing else: xv6's Makefile picks the riscv64-unknown-elf-gcc that
# install.sh installed.
#
# It also adds one line to ~/.gdbinit, so gdb-multiarch may run the .gdbinit
# file that xv6's Makefile writes in each lab folder (it connects gdb to
# QEMU). The line trusts every folder under the labs folder this script sits
# in (~/labs when you cloned the labs there).
#
# Safe to run more than once: apt skips packages that are already installed,
# and the line is added only once.
set -euo pipefail

if [ "$#" -ne 0 ]; then echo "Usage: bash install-xv6.sh" >&2; exit 2; fi

PACKAGES=(qemu-system-misc gdb-multiarch bc python3)

say() { printf '\n==> %s\n' "$*"; }

# 1. Check that this is Ubuntu 24.04.
if [ -r /etc/os-release ]; then
  . /etc/os-release
else
  ID=unknown VERSION_ID=unknown
fi
if [ "${ID:-}" != "ubuntu" ] || [ "${VERSION_ID:-}" != "24.04" ]; then
  echo "Warning: this script is tested on Ubuntu 24.04; you have ${ID:-?} ${VERSION_ID:-?}." >&2
  echo "Continuing anyway." >&2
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

# 4. Let gdb run the .gdbinit files in your xv6 lab folders. Without this,
#    gdb-multiarch says "auto-loading has been declined by your `auto-load
#    safe-path'" and does not connect to QEMU. A folder on this line covers
#    every file below it. The labs folder is the one above setup/; if this
#    script is not in a setup/ folder, it is ~/labs.
HERE="$(cd "$(dirname "$0")" && pwd)"
if [ "$(basename "$HERE")" = setup ]; then
  LABS="$(dirname "$HERE")"
else
  LABS="$HOME/labs"
fi
GDBINIT="$HOME/.gdbinit"
LINE="add-auto-load-safe-path $LABS"
if ! grep -qsxF "$LINE" "$GDBINIT"; then
  echo "$LINE" >> "$GDBINIT"
  say "Added '$LINE' to $GDBINIT"
fi

# check-xv6.sh sits next to this script; its full path works in any folder.
say "Done. Now run: bash $HERE/check-xv6.sh"
