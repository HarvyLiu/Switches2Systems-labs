#!/usr/bin/env bash
# test.sh: checks the three programs in this folder. Run it with: make test
# For each program it prints PASS or FAIL and the reason, and at the end
# how many passed. Its exit status is 0 only when all three pass.
#
# Each program is built with every warning turned into an error (-Werror)
# and with two checkers, AddressSanitizer and UndefinedBehaviorSanitizer,
# which a later chapter explains. The test builds are called *-test, so
# your own ./warnings, ./swap and ./count are left alone.
set -u

CC=${CC:-gcc}
FLAGS="-std=c17 -Wall -Wextra -Werror -g -O0 -fsanitize=address,undefined -fno-sanitize-recover=undefined"
PASSED=0
FAILED=0

pass() { printf 'PASS  %s\n' "$1"; PASSED=$((PASSED + 1)); }
fail() { printf 'FAIL  %s: %s\n' "$1" "$2"; FAILED=$((FAILED + 1)); }

# build NAME: compile NAME.c to NAME-test; on failure, say how many problems
build() {
  if $CC $FLAGS -o "$1-test" "$1.c" 2> "$1-test.log"; then
    rm -f "$1-test.log"
    return 0
  fi
  local n
  n=$(grep -c ': error: ' "$1-test.log")
  fail "$1" "does not compile with -Wall -Wextra -Werror ($n problems; build it yourself to see them)"
  rm -f "$1-test.log"
  return 1
}

# warnings: no warnings, and exactly the two right lines
if build warnings; then
  out=$(./warnings-test 2>&1)
  want=$'balance under the limit\ntotal: 3000000000'
  if [ "$out" = "$want" ]; then pass warnings
  else fail warnings "printed the wrong lines (run ./warnings to see them)"
  fi
fi

# swap: x and y really swapped
if build swap; then
  out=$(./swap-test 2>&1)
  if [ "$out" = "x = 7, y = 3" ]; then pass swap
  else fail swap "printed \"$out\", want \"x = 7, y = 3\""
  fi
fi

# count: the exit status is the answer
if build count; then
  ./count-test > /dev/null 2>&1
  status=$?
  if [ "$status" -eq 6 ]; then pass count
  else fail count "exit status $status, want the number of multiples of 3 from 1 to 20"
  fi
fi

rm -f warnings-test swap-test count-test
printf 'Passed: %d of 3\n' "$PASSED"
[ "$FAILED" -eq 0 ]
