#!/usr/bin/env bash
# Switches -> Systems: check that the Rust toolchain from install-rust.sh works.
# Prints OK or FAIL for each item, then a summary. Exit status is the number of FAILs.
#
#   bash check-rust.sh
set -u   # no pipefail: in "prog | grep" only grep decides the result

RUSTUP_VERSION=1.29.3
STABLE=1.100.1
NIGHTLY=nightly-2026-11-26
TARGET=riscv32im-unknown-none-elf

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

# Every cargo below works offline: the test programs have no dependencies.
export CARGO_NET_OFFLINE=true

# A no_std library for the course machine: no operating system, no std.
cat > rv.rs <<'EOF'
#![no_std]
#[unsafe(no_mangle)]
pub extern "C" fn steps(mut n: u32) -> u32 {
    let mut s = 0;
    while n != 1 { n = if n % 2 == 1 { 3 * n + 1 } else { n / 2 }; s += 1; }
    s
}
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! { loop {} }
EOF

# A program whose undefined behavior Miri finds (an out-of-bounds read).
cat > ub.rs <<'EOF'
fn main() { let a = [1u8, 2, 3]; let p = a.as_ptr(); let x = unsafe { *p.add(3) }; println!("{x}"); }
EOF

rustup_ok()   { rustup --version 2>/dev/null | grep -q "^rustup $RUSTUP_VERSION "; }
stable_ok()   { rustc --version | grep -q "^rustc $STABLE "; }
default_ok()  { rustup default | grep -q "^$STABLE-"; }
new_run_ok()  ( cargo new -q hello && cd hello && [ "$(cargo run -q)" = "Hello, world!" ]; )
test_ok()     ( cd hello && printf '#[test]\nfn adds() { assert_eq!(2 + 2, 4); }\n' >> src/main.rs && cargo test -q 2>&1 | grep -q '^test result: ok. 1 passed'; )
fmt_ok()      ( cd hello && cargo fmt && cargo fmt --check; )
clippy_ok()   ( cd hello && cargo clippy -q -- -D warnings; )
target_ok()   { rustup target list --installed | grep -qx "$TARGET"; }
rv32_ok()     { rustc --target "$TARGET" --crate-type lib --emit obj -C opt-level=2 rv.rs -o rv.o \
                && file rv.o | grep -q 'ELF 32-bit LSB relocatable, UCB RISC-V'; }
rv32_sym_ok() { [ -e rv.o ] && riscv64-unknown-elf-nm rv.o | grep -q ' T steps$'; }
miri_ok()     ( cargo new -q ub && cp ub.rs ub/src/main.rs && cd ub && ! cargo "+$NIGHTLY" miri run -q 2>miri.txt; grep -q 'Undefined Behavior' miri.txt; )

echo "Switches -> Systems Rust check"
echo
echo "Tools on your PATH:"
for t in rustup rustc cargo; do
  check "$t" have "$t"
done
if ! have cargo && [ -x "$HOME/.cargo/bin/cargo" ]; then
  echo "  (Rust is installed, but this terminal's PATH does not have it yet."
  echo "   Open a new terminal, or run: . \"\$HOME/.cargo/env\")"
fi
echo
echo "Tools that work:"
if have rustc && have cargo; then
  have rustup && check "rustup is version $RUSTUP_VERSION" rustup_ok
  check "rustc is version $STABLE ($(rustc --version | awk '{print $2}'))" stable_ok
  check "rustup's default toolchain is $STABLE" default_ok
  check "cargo new and cargo run print Hello, world!" new_run_ok
  check "cargo test runs a test" test_ok
  check "cargo fmt formats the code" fmt_ok
  check "cargo clippy finds nothing to warn about" clippy_ok
  check "the $TARGET target is installed" target_ok
  check "rustc builds a no_std object for RV32 (rv32im)" rv32_ok
  have riscv64-unknown-elf-nm && check "the RV32 object defines steps" rv32_sym_ok
  check "Miri ($NIGHTLY) finds an out-of-bounds read" miri_ok
fi

echo
echo "Passed: $PASS   Failed: $FAILS"
if [ "$FAILS" -ne 0 ]; then
  echo "Something failed. Run install-rust.sh again, then this check."
fi
exit "$FAILS"
