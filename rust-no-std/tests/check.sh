#!/usr/bin/env bash
# tests/check.sh: the checks of the rust-no-std lab. make test runs them
# after building the images. Directly: bash tests/check.sh
#
#   sections  link.ld placed hello: _start at 0x00010000, the stack top
#             at 0x00080000 (nm)
#   part17    link.ld and start.s are the ones in your bare-metal lab
#             (skipped if $BARE has no link.ld)
#   start     hello exits with status 7: main's result, through start.s
#             and EXIT
#   console   checkpoint 1: hello prints tests/hello.out
#   panic     checkpoint 2: oops prints tests/oops.out and exits with 101
#
# The programs run on your emulator, $EMU (make passes it), as
#   $EMU NAME.text.bin NAME.data.bin
# What it prints after the program's own output (such as a register dump,
# or a message on stderr) is ignored.

set -u
CROSS=${CROSS:-riscv64-unknown-elf-}
EMU=${EMU:-../emu/emu}
BARE=${BARE:-../bare-metal}
NM=${CROSS}nm
OUT=target/riscv32im-unknown-none-elf/release
TIMEOUT=20

passed=0
failed=0
skipped=0
pass() { echo "PASS  $1"; passed=$((passed + 1)); }
fail() { echo "FAIL  $1"; failed=$((failed + 1)); }
skip() { echo "SKIP  $1"; skipped=$((skipped + 1)); }
# Indented detail lines under a FAIL.
detail() { sed 's/^/        /'; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# ------------------------------------------------------------- sections

addr() { "$NM" "$OUT/hello" | awk -v s="$1" '$3 == s { print $1 }'; }
if [ ! -f "$OUT/hello" ]; then
  fail "sections: $OUT/hello is missing (make)"
else
  start=$(addr _start)
  top=$(addr __stack_top)
  if [ "$start" = 00010000 ] && [ "$top" = 00080000 ]; then
    pass "sections: _start is at 0x00010000 and __stack_top is 0x00080000"
  else
    fail "sections: _start is at 0x${start:-?} and __stack_top is 0x${top:-?}, not 0x00010000 and 0x00080000: did cargo link with link.ld? (.cargo/config.toml)"
  fi
fi

# --------------------------------------------------------------- part17

if [ -f "$BARE/link.ld" ] && [ -f "$BARE/start.s" ]; then
  differ=""
  for f in link.ld start.s; do
    cmp -s "$f" "$BARE/$f" || differ="$differ $f"
  done
  if [ -z "$differ" ]; then
    pass "part17: link.ld and start.s are the ones in $BARE"
  else
    fail "part17:$differ differ(s) from $BARE (make part17 copies yours here)"
  fi
else
  skip "part17: no link.ld and start.s in $BARE to compare with (make test BARE=path)"
fi

# ----------------------------------------------------------- the programs

# run NAME: run NAME on the emulator; its console goes to $work/NAME.out,
# its exit status to $work/NAME.status. Returns 1 if there is no emulator.
run() {
  timeout "$TIMEOUT" "$EMU" "$1.text.bin" "$1.data.bin" > "$work/$1.out" 2> "$work/$1.err"
  echo $? > "$work/$1.status"
}

# prefix FILE WANT: FILE starts with exactly the bytes of WANT.
prefix() {
  local n
  n=$(wc -c < "$2")
  [ "$(wc -c < "$1")" -ge "$n" ] && cmp -s -n "$n" "$1" "$2"
}

if [ ! -x "$EMU" ]; then
  for c in "start: hello" "console: hello" "panic: oops"; do
    fail "$c: no emulator at $EMU (make test EMU=path, or EMU = path in config.mk)"
  done
else
  run hello
  run oops

  st=$(cat "$work/hello.status")
  if [ "$st" -eq 7 ]; then
    pass "start: hello exits with status 7 (main's result, through start.s and EXIT)"
  else
    fail "start: hello exits with status $st, not 7"
    head -n 3 "$work/hello.err" | detail
  fi

  if prefix "$work/hello.out" tests/hello.out; then
    pass "console: hello prints tests/hello.out"
  else
    fail "console: hello prints $(wc -c < "$work/hello.out") byte(s), not the $(wc -c < tests/hello.out) of tests/hello.out. It printed (od -c):"
    od -c "$work/hello.out" | head -n 4 | detail
  fi

  st=$(cat "$work/oops.status")
  if [ "$st" -eq 101 ] && prefix "$work/oops.out" tests/oops.out; then
    pass "panic: oops prints \"panic\" and exits with status 101"
  else
    fail "panic: oops exits with status $st and prints $(wc -c < "$work/oops.out") byte(s); tests/oops.out and status 101 were expected:"
    { cat "$work/oops.out"; head -n 2 "$work/oops.err"; } | head -n 4 | detail
  fi
fi

total=$((passed + failed))
if [ "$skipped" -gt 0 ]; then
  echo "rust-no-std: $passed of $total checks pass ($skipped skipped)."
else
  echo "rust-no-std: $passed of $total checks pass."
fi
[ "$failed" -eq 0 ]
