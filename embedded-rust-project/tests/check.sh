#!/usr/bin/env bash
# tests/check.sh: the checks of the embedded-rust-project lab (make test).
# Directly: bash tests/check.sh
#
#   checkpoint 1   pin/tests/typestate.rs: what each method of the course pin
#                  does, on this computer (src/regs.rs writes the calls down)
#   checkpoint 2   pin/tests/traits.rs: the pin through embedded-hal's traits
#   checkpoint 3   logic/tests/game.rs: the game's rules (Part 30's numbers)
#   checkpoint 4   logic/tests/shared.rs: shared::tick() and shared::take()
#   miri           the same four files again under Miri, once they all pass
#   errors         the programs in tests/fail/ do not compile, each with its
#                  error code (the first five need checkpoints 1 and 2)
#   game           the game builds for the chip, and espflash makes game.bin

set -u
CARGO=${CARGO:-cargo}
NIGHTLY=${NIGHTLY:-nightly-2026-11-26}
HOST=x86_64-unknown-linux-gnu
OUT=target/riscv32imc-unknown-none-elf/release

passed=0
failed=0
pass() { echo "PASS  $1"; passed=$((passed + 1)); }
fail() { echo "FAIL  $1"; failed=$((failed + 1)); }
# Indented detail lines under a FAIL.
detail() { sed 's/^/        /'; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# ------------------------------------------------------ checkpoints 1 to 4

# host PACKAGE TEST CHECKPOINT: build and run one check file on this
# computer and count its PASS and FAIL lines.
host_ok=1
host() {
  local pkg=$1 t=$2 cp=$3
  if ! timeout 300 "$CARGO" test -p "$pkg" --target "$HOST" --locked --test "$t" --no-run > "$work/$t.log" 2>&1; then
    fail "$t: $pkg/tests/$t.rs does not build (checkpoint $cp):"
    grep -E -A 6 '^error' "$work/$t.log" | head -n 14 | detail
    host_ok=0
    return
  fi
  timeout 60 "$CARGO" test -p "$pkg" --target "$HOST" --locked --test "$t" -q > "$work/$t.out" 2> "$work/$t.err"
  local rc=$?
  grep -E '^(PASS|FAIL)  ' "$work/$t.out" > "$work/$t.lines"
  if [ -s "$work/$t.lines" ]; then
    cat "$work/$t.lines"
    passed=$((passed + $(grep -c '^PASS' "$work/$t.lines")))
    local f
    f=$(grep -c '^FAIL' "$work/$t.lines")
    failed=$((failed + f))
    [ "$f" -eq 0 ] || host_ok=0
    # A check that never returns, or crashes the program, prints no FAIL
    # line of its own: the exit status still says so.
    if [ "$rc" -eq 124 ]; then
      fail "$t: $pkg/tests/$t.rs did not finish in 60 s: the check after the last line above never returns (checkpoint $cp)"
      grep -A 3 'cannot return without recursing' "$work/$t.log" | head -n 4 | detail
      host_ok=0
    elif [ "$rc" -ne 0 ] && [ "$f" -eq 0 ]; then
      fail "$t: $pkg/tests/$t.rs stopped before its last check (checkpoint $cp):"
      grep -E 'overflow|fatal|signal|panicked' "$work/$t.err" | tail -n 3 | detail
      host_ok=0
    fi
  else
    fail "$t: $pkg/tests/$t.rs printed no PASS or FAIL line (checkpoint $cp):"
    tail -n 5 "$work/$t.err" | detail
    host_ok=0
  fi
}

host course-pin typestate 1
host course-pin traits 2
host reaction-logic game 3
host reaction-logic shared 4

# ------------------------------------------------------------------- miri

# Miri runs each check file step by step and stops at undefined behavior
# (Part 25). It is slow, so it runs only once the checks above all pass.
if [ "$host_ok" = 0 ]; then
  fail "miri: not run until the checks of checkpoints 1 to 4 pass"
else
  for pt in "course-pin typestate" "course-pin traits" "reaction-logic game" "reaction-logic shared"; do
    set -- $pt
    if timeout 300 "$CARGO" "+$NIGHTLY" miri test -p "$1" --target "$HOST" --locked --test "$2" -q > "$work/miri-$2.out" 2> "$work/miri-$2.err"; then
      pass "miri: $1/tests/$2.rs runs under Miri with no undefined behavior ($(grep -c '^PASS' "$work/miri-$2.out") checks pass)"
    else
      fail "miri: $1/tests/$2.rs under Miri:"
      { grep -E '^(FAIL|error)' "$work/miri-$2.out" "$work/miri-$2.err" | cut -d: -f2-; tail -n 3 "$work/miri-$2.err"; } | head -n 10 | detail
    fi
  done
fi

# ----------------------------------------------------------------- errors

for e in "set-input E0599 1" "output-read E0599 1" "pin-twice E0382 1" "input-as-output E0277 2" "output-as-input E0277 2" "static-refcell E0277 4" "no-token E0061 4"; do
  set -- $e
  if timeout 300 "$CARGO" build --release --locked --example "$1" > "$work/$1.log" 2>&1; then
    fail "errors: tests/fail/$1.rs compiled; it should fail with $2 (checkpoint $3)"
  elif grep -q "^error\[$2\]" "$work/$1.log"; then
    pass "errors: tests/fail/$1.rs does not compile: $(grep -m1 "^error\[$2\]" "$work/$1.log")"
  else
    fail "errors: tests/fail/$1.rs fails, but not with $2 (checkpoint $3):"
    grep -m3 '^error' "$work/$1.log" | detail
  fi
done

# ------------------------------------------------------------------- game

if ! timeout 600 "$CARGO" build --release --locked > "$work/game.log" 2>&1; then
  fail "game: cargo build --release does not build src/main.rs:"
  grep -E -A 6 '^error' "$work/game.log" | head -n 14 | detail
elif ! espflash save-image --chip esp32c3 "$OUT/game" game.bin > "$work/save.log" 2>&1; then
  fail "game: espflash save-image failed:"
  tail -n 5 "$work/save.log" | detail
else
  pass "game: game.bin is built, $(stat -c %s game.bin) bytes (play it on Wokwi with diagram.json)"
fi

total=$((passed + failed))
echo "embedded-rust-project: $passed of $total checks pass."
[ "$failed" -eq 0 ]
