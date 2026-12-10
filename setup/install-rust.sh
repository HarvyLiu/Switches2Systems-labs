#!/usr/bin/env bash
# Switches -> Systems: install the pinned Rust toolchain used from Part 24 on.
# For Ubuntu 24.04 (WSL2 on Windows, a Linux VM on macOS, or native Linux),
# after install.sh (Rust uses its gcc to link programs that run on this
# computer).
#
#   bash install-rust.sh
#
# It installs Rust 1.100.1 with clippy, rustfmt and the RV32IM target (Part 24
# on), and nightly-2026-11-26 with Miri (Part 25). About 1.6 GB.
#
# Safe to run more than once: rustup skips what is already installed.
# Everything goes into your home folder (~/.rustup and ~/.cargo); only apt
# needs sudo.
set -euo pipefail

RUSTUP_VERSION=1.29.3
STABLE=1.100.1
NIGHTLY=nightly-2026-11-26
TARGET=riscv32im-unknown-none-elf

if [ "$#" -ne 0 ]; then echo "Usage: bash install-rust.sh" >&2; exit 2; fi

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

# 2. Which rustup-init to download: x86-64 (most PCs) or ARM64 (Apple
#    silicon), and the SHA-256 that rust-lang.org publishes for that file.
case "$(uname -m)" in
  x86_64)
    HOST=x86_64-unknown-linux-gnu
    RUSTUP_SHA256=b1c8cb14e30889e7e2999e6b69e62d9e9b9ffc0f4df8180564d306d9680e6c55 ;;
  aarch64)
    HOST=aarch64-unknown-linux-gnu
    RUSTUP_SHA256=9f608c142e0e38a78957d0661ba1dfaf0b6fb37184cfaa4b9a0aa57af6184282 ;;
  *) echo "Error: there is no pinned Rust for $(uname -m) in this script." >&2; exit 1 ;;
esac

# 3. curl downloads rustup-init; build-essential (from install.sh) gives the
#    linker (cc) that cargo uses for programs that run on this computer.
if ! command -v curl >/dev/null 2>&1 || ! command -v cc >/dev/null 2>&1; then
  if [ "$(id -u)" -eq 0 ]; then
    SUDO=""
  elif command -v sudo >/dev/null 2>&1; then
    SUDO="sudo"
    say "sudo may ask for your Linux password (typing shows nothing; press Enter when done)."
  else
    echo "Error: run this as root, or install sudo first." >&2
    exit 1
  fi
  say "Installing curl and build-essential"
  $SUDO env DEBIAN_FRONTEND=noninteractive apt-get update
  $SUDO env DEBIAN_FRONTEND=noninteractive apt-get install -y curl ca-certificates build-essential
fi

# 4. rustup, the tool that installs and switches Rust versions. Pinned: this
#    exact rustup-init, checked against the SHA-256 above before it runs.
CARGO_BIN="$HOME/.cargo/bin"
if [ ! -x "$CARGO_BIN/rustup" ]; then
  say "Downloading rustup-init $RUSTUP_VERSION for $HOST"
  TMP="$(mktemp -d)"
  trap 'rm -rf "$TMP"' EXIT
  URL="https://static.rust-lang.org/rustup/archive/$RUSTUP_VERSION/$HOST/rustup-init"
  curl --proto '=https' --tlsv1.2 -sSf -o "$TMP/rustup-init" "$URL"
  if ! (cd "$TMP" && echo "$RUSTUP_SHA256  rustup-init" | sha256sum -c --quiet); then
    echo "Error: the downloaded rustup-init is not the file this script expects (its SHA-256 differs). Nothing was installed." >&2
    exit 1
  fi
  chmod +x "$TMP/rustup-init"
  say "Installing Rust $STABLE (rustup adds ~/.cargo/bin to PATH in ~/.profile and ~/.bashrc)"
  # -q: no progress bars; --profile minimal: rustc, cargo and the standard library only.
  # rustup-init 1.29.3 ends by looking for a C compiler, and the library it
  # uses for that prints about 30 build-script lines such as
  # "cargo:rerun-if-env-changed=CC" and "CFLAGS = None". They mean nothing
  # here, so grep leaves them out (pipefail still reports a failed install).
  "$TMP/rustup-init" -y -q --profile minimal --default-toolchain "$STABLE" \
    -c clippy,rustfmt -t "$TARGET" \
    | { grep -v -e '^cargo:rerun-if-env-changed=' -e '^[A-Za-z0-9_-]* = None$' || true; }
fi

# This script's own PATH; your terminal gets it from ~/.cargo/env (see the end).
. "$HOME/.cargo/env"

# rustup normally replaces itself with the newest rustup whenever it installs
# or updates a toolchain. The course pins rustup $RUSTUP_VERSION (checked
# above), so this turns that off for your user (it is saved in
# ~/.rustup/settings.toml), and the two installs below say --no-self-update.
rustup set auto-self-update disable

# 5. The pinned versions, installed again here so that a rerun (or an older
#    rustup install) ends up exactly like a fresh one.
say "Rust $STABLE with clippy, rustfmt and the $TARGET target"
rustup toolchain install "$STABLE" --no-self-update --profile minimal -c clippy,rustfmt -t "$TARGET"
rustup default "$STABLE"

# 6. Miri runs a program step by step and reports undefined behavior (Part 25).
#    It needs a nightly toolchain; this date is pinned. miri setup builds the
#    standard library for Miri once (it downloads the crates it needs).
say "$NIGHTLY with Miri"
rustup toolchain install "$NIGHTLY" --no-self-update --profile minimal -c miri,rust-src
cargo "+$NIGHTLY" miri setup

# check-rust.sh sits next to this script; its full path works in any folder,
# including a new terminal's (such as ~/labs/setup/check-rust.sh).
say "Done. Open a new terminal (or run: . \"\$HOME/.cargo/env\"), then run: bash $(cd "$(dirname "$0")" && pwd)/check-rust.sh"
