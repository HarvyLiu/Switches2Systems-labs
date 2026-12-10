#!/usr/bin/env bash
# Switches -> Systems: the two extra pieces Part 31 (embedded Rust on the
# ESP32-C3) needs. For Ubuntu 24.04, after install-rust.sh (Part 24) and
# install-esp.sh (Part 30).
#
#   bash install-rust-esp.sh
#
# 1. The rustup target riscv32imc-unknown-none-elf for the course's Rust
#    1.100.1: the ESP32-C3 is RV32IMC, and Part 24's rv32im target has no C
#    (compressed) instructions. About 62 MB.
# 2. espflash 4.7.0, which turns the ELF file cargo makes into the app image
#    Wokwi runs (espflash save-image). cargo builds it from crates.io: about
#    2 minutes, a 21 MB program in ~/.cargo/bin. No apt packages.
#
# Safe to run more than once: rustup skips the target if it is there, and
# espflash is built again only if ~/.cargo/bin has another version.
# Everything goes into your home folder; nothing needs sudo.
set -euo pipefail

STABLE=1.100.1
TARGET=riscv32imc-unknown-none-elf
ESPFLASH_VERSION=4.7.0

if [ "$#" -ne 0 ]; then echo "Usage: bash install-rust-esp.sh" >&2; exit 2; fi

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

# 2. Rust from install-rust.sh must be there (this script's PATH may not have
#    it yet in a terminal opened before that install).
if [ -r "$HOME/.cargo/env" ]; then . "$HOME/.cargo/env"; fi
if ! command -v rustup >/dev/null 2>&1; then
  echo "Error: rustup is not installed. Run install-rust.sh first." >&2
  exit 1
fi

# 3. The target, for the pinned toolchain only.
say "The $TARGET target for Rust $STABLE"
rustup target add --toolchain "$STABLE" "$TARGET"

# 4. espflash, pinned. --locked builds it with the exact crate versions
#    espflash's own Cargo.lock names.
if [ "$(espflash --version 2>/dev/null | awk '{print $2}')" = "$ESPFLASH_VERSION" ]; then
  say "espflash $ESPFLASH_VERSION is already installed"
else
  say "Building espflash $ESPFLASH_VERSION (about 2 minutes)"
  cargo "+$STABLE" install "espflash@$ESPFLASH_VERSION" --locked
fi

# check-rust-esp.sh sits next to this script; its full path works in any folder.
say "Done. Now run: bash $(cd "$(dirname "$0")" && pwd)/check-rust-esp.sh"
