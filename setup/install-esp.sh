#!/usr/bin/env bash
# Switches -> Systems: install esptool, the one extra tool Part 30 needs.
# For Ubuntu 24.04 (WSL2 on Windows, a Linux VM on macOS, or native Linux),
# after install.sh (the course's RISC-V gcc builds the ESP32-C3 programs).
#
#   bash install-esp.sh
#
# esptool turns the ELF file gcc makes into the image format the ESP32-C3's
# ROM bootloader loads (esptool elf2image). Ubuntu 24.04's package is
# esptool 4.7.0: about 2 MB to download, 8 MB on disk. Nothing else: no
# ESP-IDF, no other compiler, no account anywhere.
#
# Safe to run more than once: apt skips a package that is already installed.
set -euo pipefail

if [ "$#" -ne 0 ]; then echo "Usage: bash install-esp.sh" >&2; exit 2; fi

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

say "Installing esptool"
"${APT[@]}" install -y esptool

# check-esp.sh sits next to this script; its full path works in any folder.
say "Done. Now run: bash $(cd "$(dirname "$0")" && pwd)/check-esp.sh"
