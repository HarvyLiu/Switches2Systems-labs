#!/usr/bin/env bash
# check.sh: the tests for this lab, run by `make test`. Prints PASS or FAIL
# lines and exits 1 at the first problem. You don't need to read it yet.
CC=gcc
CFLAGS="-std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined -fno-sanitize-recover=undefined"

fail() {
    echo "FAIL  $1"
    exit 1
}

for f in main.c collatz.c collatz.h; do
    [ -f "$f" ] || fail "$f is missing: split steps.c into main.c, collatz.c and collatz.h"
done
echo "PASS  the three files exist"

# 1. Separate compilation: every .c file on its own.
mkdir -p .check
for f in main.c collatz.c digits.c test_collatz.c; do
    $CC $CFLAGS -c "$f" -o ".check/${f%.c}.o" || fail "$f does not compile on its own (read the errors above)"
done
echo "PASS  each .c file compiles on its own"

# 2. The tests link three object files: yours and the classmate's.
$CC $CFLAGS -o .check/tests .check/test_collatz.o .check/collatz.o .check/digits.o \
    || fail "the tests do not link (read the linker's error above)"
echo "PASS  test_collatz.o, collatz.o and digits.o link"
./.check/tests || fail "a test of collatz_steps, longest_start or even_digits failed"

# 3. The split program prints exactly what the one-file program printed.
$CC $CFLAGS -o .check/steps .check/main.o .check/collatz.o \
    || fail "main.o and collatz.o do not link (read the linker's error above)"
$CC $CFLAGS -o .check/one steps.c || fail "steps.c does not compile any more: leave it as it was"
./.check/one > .check/want.txt
./.check/steps > .check/got.txt || fail "the split program did not exit with status 0"
cmp -s .check/want.txt .check/got.txt \
    || fail "main.o + collatz.o print something different from steps.c (compare ./steps with the one-file program)"
echo "PASS  main.o + collatz.o print the same as steps.c"

# 4. What each object file shows the others (capital letters in nm).
globals() { nm "$1" | awk '$2 ~ /^[A-Z]$/ && $2 != "U" { print $3 }' | grep -v '^_' | sort | tr '\n' ' '; }
[ "$(globals .check/main.o)" = "main " ] \
    || fail "main.c should define only main, but main.o defines: $(globals .check/main.o)"
[ "$(globals .check/collatz.o)" = "collatz_steps longest_start " ] \
    || fail "collatz.o should show other files only collatz_steps and longest_start, but it shows: $(globals .check/collatz.o)"
echo "PASS  main.o shares only main; collatz.o shares only collatz_steps and longest_start"
echo "All tests passed."
