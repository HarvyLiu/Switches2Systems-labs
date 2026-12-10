#!/usr/bin/env bash
# Switches -> Systems: check that install-rust-esp.sh worked: the ESP32-C3
# target and espflash. Prints OK or FAIL for each item, then a summary.
# Exit status is the number of FAILs.
#
#   bash check-rust-esp.sh
set -u   # no pipefail: in "prog | grep" only grep decides the result

STABLE=1.100.1
TARGET=riscv32imc-unknown-none-elf
ESPFLASH_VERSION=4.7.0

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cd "$WORK"

PASS=0
FAILS=0

check() {
  local label="$1"; shift
  if "$@" >"$WORK/out.txt" 2>&1; then
    printf '  OK    %s\n' "$label"
    PASS=$((PASS + 1))
  else
    printf '  FAIL  %s\n' "$label"
    sed -n '1,3s/^/          | /p' "$WORK/out.txt"
    FAILS=$((FAILS + 1))
  fi
}

have() { command -v "$1" >/dev/null 2>&1; }

# A no_std library for the ESP32-C3: no operating system, no std, no crates.
cat > c3.rs <<'RS'
#![no_std]
#[unsafe(no_mangle)]
pub extern "C" fn steps(mut n: u32) -> u32 {
    let mut s = 0;
    while n != 1 { n = if n % 2 == 1 { 3 * n + 1 } else { n / 2 }; s += 1; }
    s
}
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! { loop {} }
RS

target_ok()   { rustup target list --installed --toolchain "$STABLE" | grep -qx "$TARGET"; }
c3_ok()       { rustc "+$STABLE" --target "$TARGET" --crate-type lib --emit obj -C opt-level=2 c3.rs -o c3.o \
                && file c3.o | grep -q 'ELF 32-bit LSB relocatable, UCB RISC-V, RVC'; }
espflash_ok() { [ "$(espflash --version 2>/dev/null | awk '{print $2}')" = "$ESPFLASH_VERSION" ]; }
help_ok()     { espflash save-image --help | grep -q -- '--chip'; }

echo "Switches -> Systems embedded Rust (ESP32-C3) check"
echo
echo "Tools on your PATH:"
for t in rustup rustc espflash; do
  check "$t" have "$t"
done
if ! have espflash && [ -x "$HOME/.cargo/bin/espflash" ]; then
  echo "  (espflash is installed, but this terminal's PATH does not have it yet."
  echo "   Open a new terminal, or run: . \"\$HOME/.cargo/env\")"
fi
echo
echo "Tools that work:"
if have rustup && have rustc; then
  check "the $TARGET target is installed for Rust $STABLE" target_ok
  check "rustc builds a no_std object for the ESP32-C3 (RV32IMC)" c3_ok
fi
if have espflash; then
  check "espflash is version $ESPFLASH_VERSION ($(espflash --version 2>/dev/null | awk '{print $2}'))" espflash_ok
  check "espflash has save-image (it makes the app image Wokwi runs)" help_ok
fi

echo
echo "Passed: $PASS   Failed: $FAILS"
if [ "$FAILS" -ne 0 ]; then
  echo "Something failed. Run install-rust.sh, then install-rust-esp.sh, then this check."
fi
exit "$FAILS"
