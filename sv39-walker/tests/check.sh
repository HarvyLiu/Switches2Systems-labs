#!/usr/bin/env bash
# tests/check.sh: the tests of the sv39-walker lab. make runs them:
#   make test-walk        walk       tests/walk/*.sv39
#   make test-faults      faults     tests/faults/*.sv39
#   make test-xv6         xv6        tests/xv6/*.sv39
#   make test             all three
# Directly: bash tests/check.sh walk faults xv6
#
# Each tests/GROUP/NAME.sv39 runs through ./walker, which compares its lines
# with tests/GROUP/NAME.out: what the course's Sv39 walker (the one behind
# the chapter's widget) answers for the same file. The tests/xv6 files hold
# PTEs dumped from the real xv6 kernel under QEMU 8.2.2, and QEMU's own
# translations agree with their .out files. The cause, the step, the
# PA, the level and the A/D write must match; a different reason word only
# gets a note.

set -u
TIMEOUT=10
# A sanitizer report exits 3, so it is not taken for wrong lines (1).
export ASAN_OPTIONS=exitcode=3 UBSAN_OPTIONS=exitcode=3:print_stacktrace=1

passed=0
failed=0
pass() { echo "PASS  $1"; passed=$((passed + 1)); }
fail() { echo "FAIL  $1"; failed=$((failed + 1)); }
detail() { sed 's/^/        /'; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

check_group() {
  local group=$1 f name out st first
  if [ ! -x ./walker ]; then
    fail "$group: ./walker is missing (make)"
    return
  fi
  for f in tests/"$group"/*.sv39; do
    name=$(basename "$f" .sv39)
    out=$work/$name.txt
    timeout $TIMEOUT ./walker "$f" "tests/$group/$name.out" > "$out" 2>&1
    st=$?
    if [ $st -eq 0 ]; then
      pass "$group: $name: $(grep -v '^note:' "$out" | tail -n 1)"
      grep '^note:' "$out" | detail
    elif [ $st -eq 124 ]; then
      fail "$group: $name: ./walker did not stop within $TIMEOUT seconds: a walk that never ends?"
    elif [ $st -eq 1 ]; then
      first=$(grep -v '^note:' "$out" | head -n 1)
      fail "$group: $name: $first"
      grep -v '^note:' "$out" | tail -n +2 | detail
      echo "($f says what each access is for)" | detail
    else
      fail "$group: $name: ./walker stopped with exit status $st$([ $st -eq 3 ] && echo ", a sanitizer report"):"
      head -n 20 "$out" | detail
    fi
  done
}

[ $# -gt 0 ] || set -- walk faults xv6
for g in "$@"; do
  case $g in
    walk | faults | xv6) check_group "$g" ;;
    *) echo "unknown test: $g (walk, faults, xv6)"; exit 2 ;;
  esac
done

echo "$passed passed, $failed failed."
[ $failed -eq 0 ]
