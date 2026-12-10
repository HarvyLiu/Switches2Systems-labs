#!/bin/sh
# test.sh: run ./myecho_test (built with the sanitizers) on a few command lines.
# Prints one line per check and exits 1 if any fails.

failures=0
BIN=./myecho_test

pass() { printf 'PASS  %s\n' "$1"; }
fail() { printf 'FAIL  %s: %s\n' "$1" "$2"; failures=$((failures + 1)); }

# Show a string on one line: a newline becomes \n.
show() { s=$(printf '%sX' "$1" | sed ':a;N;$!ba;s/\n/\\n/g'); printf '%s' "${s%X}"; }

# expect_out NAME WANT ARGS...   stdout must be exactly WANT, status 0. A sanitizer report on stderr is shown.
expect_out() {
    name=$1; want=$2; shift 2
    got=$($BIN "$@" 2>err.tmp; printf x); got=${got%x}
    $BIN "$@" >/dev/null 2>&1; status=$?
    if [ "$got" = "$want" ] && [ "$status" = 0 ]; then pass "$name"
    else
        extra=""; [ "$status" = 0 ] || extra=", status $status"
        fail "$name" "got \"$(show "$got")\", want \"$(show "$want")\"$extra"
        head -n 3 err.tmp
    fi
    rm -f err.tmp
}

# expect_usage NAME ARGS...   stdout empty, stderr is the usage line, status 2.
expect_usage() {
    name=$1; shift
    out=$($BIN "$@" 2>/dev/null; printf x); out=${out%x}
    err=$($BIN "$@" 2>&1 >/dev/null)
    $BIN "$@" >/dev/null 2>&1; status=$?
    if [ -n "$out" ]; then fail "$name" "stdout should be empty, got \"$(show "$out")\""
    elif [ "$err" != "usage: myecho [-n] word..." ]; then fail "$name" "stderr should be the usage line, got \"$(show "$err")\""
    elif [ "$status" != 2 ]; then fail "$name" "exit status should be 2, got $status"
    else pass "$name"; fi
}

expect_out "one word" "a
" a
expect_out "words are joined by single spaces" "a b c
" a b c
expect_out "a word with a space stays one word" "big world x
" "big world" x
expect_out "-n leaves out the newline" "a b" -n a b
expect_out "a later -n is an ordinary word" "a -n
" a -n
expect_usage "no words: usage on stderr, status 2"
expect_usage "-n alone is also a usage error" -n

if [ "$failures" -eq 0 ]; then
    echo "All tests passed."
else
    echo "$failures test(s) failed."
    exit 1
fi
