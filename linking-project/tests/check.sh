#!/usr/bin/env bash
# tests/check.sh: run one test program on $EMU, then the checks on calls.o
# and relocs.txt that the program cannot make itself.
#
#   bash tests/check.sh NAME [relocs]
#
# NAME is cp1, cp2, cp3 (one checkpoint) or test (all three). It runs
# build/NAME.text.bin and build/NAME.data.bin ($LOAD = flat, the default)
# or build/NAME.elf ($LOAD = elf) on $EMU, at most $STEPS instructions,
# and prints the program's PASS and FAIL lines. For cp2, cp3 and test it
# also reads build/calls.o's relocation entries; with "relocs" it checks
# relocs.txt against build/calls.o and build/test.elf.
set -u
name=$1
relocs=${2:-}
CROSS=${CROSS:-riscv64-unknown-elf-}
EMU=${EMU:-../emu/emu}
LOAD=${LOAD:-flat}
STEPS=${STEPS:-5000000}
TIMEOUT=${TIMEOUT:-20}
TARGET=${TARGET:-make test}
OBJDUMP=${CROSS}objdump
NM=${CROSS}nm

fails=0
fail() { echo "FAIL  $*"; fails=$((fails + 1)); }
pass() { echo "PASS  $*"; }

case $LOAD in
  flat) files="build/$name.text.bin build/$name.data.bin" ;;
  elf) files="build/$name.elf" ;;
  *) echo "LOAD must be flat or elf, not $LOAD"; exit 2 ;;
esac
if [ ! -x "$EMU" ]; then
  fail "no emulator at $EMU: say where yours is, with make test EMU=path or a line EMU = path in config.mk"
  echo "$TARGET: $fails check(s) failed"
  exit 1
fi

# The program. Its last line is "-- end of the checks"; its exit status
# is its number of FAIL lines (start.s stores main's result to EXIT).
out=$(timeout "$TIMEOUT" "$EMU" -n "$STEPS" $files 2>build/emu.err)
status=$?
printf '%s\n' "$out" | grep -E '^(PASS|FAIL)  '
nfail=$(printf '%s\n' "$out" | grep -c '^FAIL  ')
fails=$((fails + nfail))
if [ "$status" -eq 124 ]; then
  fail "$name: the program did not stop within $TIMEOUT s"
elif ! printf '%s\n' "$out" | grep -qx -- '-- end of the checks'; then
  fail "$name: the program stopped before the end of its checks (exit status $status); your emulator said:"
  sed 's/^/        /' build/emu.err
  echo "        The check after the program's last PASS or FAIL line went wrong. A function that returns to"
  echo "        the wrong place (ra not saved around a call) or loads through a pointer"
  echo "        a call wiped out (kept in a temporary) ends like this."
elif [ "$status" -ne "$nfail" ]; then
  fail "$name: the exit status is $status, but the program printed $nfail FAIL line(s): does start.s store main's result to EXIT?"
  sed 's/^/        /' build/emu.err
fi
rm -f build/emu.err

# The relocation entries in calls.o against one symbol: their types.
types() { $OBJDUMP -r build/calls.o | awk -v s="$1" '$3 == s { print $2 }'; }
has() { types "$1" | grep -qx "$2"; }

if [ "$name" = cp2 ] || [ "$name" = test ]; then
  if has square R_RISCV_CALL_PLT || has square R_RISCV_CALL; then
    pass "cp2: calls.o asks the linker for a call to square"
  else
    fail "cp2: calls.o has no call relocation against square: does sum_squares use call square?"
  fi
fi
if [ "$name" = cp3 ] || [ "$name" = test ]; then
  if has scale R_RISCV_HI20 && has scale R_RISCV_LO12_I; then
    pass "cp3: get_scale reaches scale with %hi and %lo (calls.o)"
  else
    fail "cp3: calls.o has no %hi and %lo pair against scale: does get_scale use lui with %hi(scale) and lw with %lo(scale)?"
  fi
  if has count R_RISCV_PCREL_HI20; then
    pass "cp3: bump_count reaches count with la (calls.o)"
  else
    fail "cp3: calls.o has no PC-relative relocation against count: does bump_count use la?"
  fi
fi

# relocs.txt: each answer, worked out from this build.
if [ -n "$relocs" ]; then
  answer() { awk -F= -v k="$1" '$1 ~ "^"k"[ \t]*$" { v = $2; gsub(/[ \t\r]/, "", v); print v }' relocs.txt; }
  want_type=$($OBJDUMP -r build/calls.o | awk '$3 == "square" && $2 ~ /^R_RISCV_CALL/ { print $2; exit }')
  want_insn=$($OBJDUMP -d build/test.elf | awk '/^[0-9a-f]+ <sum_squares>:/,/^$/' | awk '/<square>/ { print $3; exit }')
  s=$($NM build/test.elf | awk '$3 == "scale" { print $1 }')
  want_hi='' want_lo=''
  if [ -n "$s" ]; then
    s=$((16#$s)); hi=$(( (s + 0x800) >> 12 )); lo=$(( s - (hi << 12) ))
    want_hi=$(printf '0x%x' "$hi"); want_lo=$lo
  fi
  for k in call_type:$want_type call_became:$want_insn hi_scale:$want_hi lo_scale:$want_lo; do
    key=${k%%:*}; want=${k#*:}; got=$(answer "$key")
    if [ -z "$got" ]; then
      fail "relocs.txt: $key has no answer yet (make relocs)"
    elif [ -z "$want" ]; then
      fail "relocs.txt: $key: your build has nothing to compare it with yet (finish checkpoints 2 and 3)"
    elif [ "$got" = "$want" ]; then
      pass "relocs.txt: $key = $got"
    else
      fail "relocs.txt: $key = $got does not match your build (make relocs)"
    fi
  done
fi

if [ "$fails" -eq 0 ]; then echo "$TARGET: every check passed"; exit 0; fi
echo "$TARGET: $fails check(s) failed"
exit 1
