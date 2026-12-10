#!/usr/bin/env bash
# tests/check.sh: the checks of the embedded-rust lab. make test runs them
# after building both programs. Directly: bash tests/check.sh
#
#   red_led, button        checkpoint 1: src/lib.rs has no todo!() left in
#                          them. Whether they work, blink.bin on Wokwi shows.
#   green_setup, green_set checkpoint 2: the same, for the PAC functions
#   show, who_am_i         checkpoint 3: drivers/tests/check.rs runs the two
#                          drivers on this computer, with a fake pin and a
#                          fake I2C bus (cargo test -p drivers)
#   three-ways             checkpoint 4: hal_on, pac_on and raw_on each make
#                          one store to GPIO_OUT_W1TS (0x60004008): 0x8,
#                          0x100 and 0x108, with the same instructions
#   errors                 the programs in tests/fail/ do not compile, each
#                          with its error code

set -u
CROSS=${CROSS:-riscv64-unknown-elf-}
CARGO=${CARGO:-cargo}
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

# ------------------------------------------------------ checkpoints 1 and 2

# body FILE NAME: the lines of fn NAME in FILE, up to its closing brace.
body() { awk -v f="fn $2(" 'index($0, f) { on = 1 } on { print } on && /^}/ { exit }' "$1"; }

for c in "1 red_led" "1 button" "2 green_setup" "2 green_set"; do
  set -- $c
  if [ -z "$(body src/lib.rs "$2")" ]; then
    fail "$2: there is no fn $2( in src/lib.rs (checkpoint $1)"
  elif body src/lib.rs "$2" | grep -q 'todo!'; then
    fail "$2: $2() in src/lib.rs is still todo!() (checkpoint $1)"
  else
    pass "$2: $2() in src/lib.rs is written (checkpoint $1; run blink.bin on Wokwi to see it work)"
  fi
done

# ------------------------------------------------------------ checkpoint 3

if timeout 300 "$CARGO" test -p drivers --target "$HOST" --locked --test check --no-run > "$work/drivers.log" 2>&1; then
  timeout 60 "$CARGO" test -p drivers --target "$HOST" --locked --test check -q > "$work/check.out" 2> "$work/check.err"
  rc=$?
  grep -E '^(PASS|FAIL)  ' "$work/check.out" > "$work/lines"
  if [ -s "$work/lines" ]; then
    cat "$work/lines"
    passed=$((passed + $(grep -c '^PASS' "$work/lines")))
    f=$(grep -c '^FAIL' "$work/lines")
    failed=$((failed + f))
    # A check that never returns, or crashes the program, prints no FAIL
    # line of its own: the exit status still says so.
    if [ "$rc" -eq 124 ]; then
      fail "drivers: drivers/tests/check.rs did not finish in 60 s: the check after the last line above never returns (checkpoint 3)"
    elif [ "$rc" -ne 0 ] && [ "$f" -eq 0 ]; then
      fail "drivers: drivers/tests/check.rs stopped before its last check (checkpoint 3):"
      grep -E 'overflow|fatal|signal|panicked' "$work/check.err" | tail -n 3 | detail
    fi
  else
    fail "drivers: drivers/tests/check.rs printed no PASS or FAIL line:"
    tail -n 5 "$work/check.err" | detail
  fi
else
  fail "drivers: cargo test -p drivers does not build (checkpoint 3):"
  grep -E -A 6 '^error' "$work/drivers.log" | head -n 14 | detail
fi

# ------------------------------------------------------------ checkpoint 4

# insns FUNCTION: the instructions of FUNCTION in three-ways, one per line
# ("lui a0,0x60004"), from the raw-bytes disassembly (tests/disasm.sh).
insns() {
  CROSS="$CROSS" bash tests/disasm.sh "$OUT/three-ways" "three_ways::$1" \
    | awk -F'\t' '/^ *[0-9a-f]+:/ { print $3 ($4 == "" ? "" : " " $4) }'
}

# stores: reads insns on stdin and prints one line per store that is not to
# the stack ("0x60004008 0x8"), working out the address and the value from
# lui, li and addi; a register it cannot work out prints as "?". A jump or
# a call (j, jal, jr, jalr; not ret) prints "call".
stores() {
  awk '
    function num(s,   neg, n, i) {   # decimal or 0x hex (mawk has no strtonum)
      neg = (substr(s, 1, 1) == "-"); if (neg) s = substr(s, 2)
      if (s !~ /^0x/) return neg ? -s : s + 0
      n = 0; for (i = 3; i <= length(s); i++) n = n * 16 + index("0123456789abcdef", substr(s, i, 1)) - 1
      return neg ? -n : n }
    function hex(n) { return sprintf("0x%x", n) }
    { split($2, a, ",") }
    $1 == "lui"  { val[a[1]] = num(a[2]) * 4096; next }
    $1 == "li"   { val[a[1]] = num(a[2]); next }
    $1 == "addi" { if (a[2] in val) val[a[1]] = val[a[2]] + num(a[3]); else delete val[a[1]]; next }
    $1 == "sw"   { split(a[2], m, /[()]/); b = m[2]
                   if (b == "sp" || b == "s0") next
                   addr = (b in val) ? hex(val[b] + num(m[1])) : "?"
                   print addr, (a[1] in val) ? hex(val[a[1]]) : "?"; next }
    $1 ~ /^(j|jal|jr|jalr|tail|call)$/ { print "call"; next }
    $1 == "ret"  { next }
    { if (a[1] != "") delete val[a[1]] }'
}

if [ ! -f "$OUT/three-ways" ]; then
  fail "three-ways: $OUT/three-ways is missing (make)"
else
  ok=1
  for fw in "hal_on 0x8" "pac_on 0x100" "raw_on 0x108"; do
    set -- $fw
    insns "$1" > "$work/$1.s"
    if [ ! -s "$work/$1.s" ]; then
      fail "three-ways: there is no $1() in $OUT/three-ways (is it, or a function main() calls before it, still todo!()? checkpoint 4)"
      ok=0; continue
    fi
    stores < "$work/$1.s" > "$work/$1.st"
    if grep -q call "$work/$1.st"; then
      fail "three-ways: $1() calls another function (is it still todo!()?); want one store of $2 to GPIO_OUT_W1TS (0x60004008) and no call:"
      head -n 12 "$work/$1.s" | detail
      ok=0
    elif [ "$(cat "$work/$1.st")" != "0x60004008 $2" ]; then
      fail "three-ways: $1() makes the store(s) [$(tr '\n' ';' < "$work/$1.st" | sed 's/;$//; s/;/; /g')] (address value); want one store of $2 to GPIO_OUT_W1TS (0x60004008):"
      head -n 12 "$work/$1.s" | detail
      ok=0
    else
      pass "three-ways: $1() stores $2 to GPIO_OUT_W1TS (0x60004008) and calls nothing"
    fi
  done
  if [ "$ok" = 1 ]; then
    # The same instructions once li's value is masked.
    for f in hal_on pac_on raw_on; do sed -E 's/^li ([a-z0-9]+),.*/li \1,N/' "$work/$f.s" > "$work/$f.n"; done
    if cmp -s "$work/hal_on.n" "$work/pac_on.n" && cmp -s "$work/hal_on.n" "$work/raw_on.n"; then
      pass "three-ways: hal_on(), pac_on() and raw_on() are the same $(wc -l < "$work/hal_on.n") instructions; only li's value differs"
    else
      fail "three-ways: hal_on(), pac_on() and raw_on() are not the same instructions (make dump shows them):"
      paste -d'|' "$work/hal_on.s" "$work/pac_on.s" "$work/raw_on.s" | head -n 14 | detail
    fi
  fi
fi

# ----------------------------------------------------------------- errors

for e in "set-input E0599" "two-drivers E0382" "input-as-output E0277"; do
  set -- $e
  if timeout 300 "$CARGO" build --release --locked --example "$1" > "$work/$1.log" 2>&1; then
    fail "errors: tests/fail/$1.rs compiled; it should fail with $2"
  elif grep -q "^error\[$2\]" "$work/$1.log"; then
    pass "errors: tests/fail/$1.rs does not compile: $(grep -m1 "^error\[$2\]" "$work/$1.log")"
  else
    fail "errors: tests/fail/$1.rs fails, but not with $2:"
    grep -m3 '^error' "$work/$1.log" | detail
  fi
done

total=$((passed + failed))
echo "embedded-rust: $passed of $total checks pass."
[ "$failed" -eq 0 ]
