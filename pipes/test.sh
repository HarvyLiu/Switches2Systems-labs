#!/bin/sh
# test.sh: run ./pipe2 (or $PROG: make test sets it to ./pipe2_san, the
# sanitizer build) on a few pipelines and compare with what the shell's
# own | gives. Every run has a time limit of 5 seconds, so a pipeline that
# never ends is reported instead of hanging the test. Nothing here reads
# this script's own standard input: every run gets < /dev/null.

PROG=${PROG:-./pipe2}
passed=0
total=0

pass() { printf 'PASS  %s\n' "$1"; passed=$((passed + 1)); total=$((total + 1)); }
fail() { printf 'FAIL  %s: %s\n' "$1" "$2"; total=$((total + 1)); }

# Show a string on one line: a newline becomes \n.
show() { s=$(printf '%sX' "$1" | sed ':a;N;$!ba;s/\n/\\n/g'); printf '%s' "${s%X}"; }

# expect NAME WANT_OUT WANT_STATUS ARGS...
#   $PROG ARGS must print exactly WANT_OUT on stdout and exit WANT_STATUS.
expect() {
    name=$1; want=$2; wantst=$3; shift 3
    timeout 5 "$PROG" "$@" < /dev/null > out.tmp 2> err.tmp
    st=$?
    got=$(cat out.tmp; printf x); got=${got%x}
    if [ "$st" = 124 ]; then
        fail "$name" "still running after 5 seconds. Is a write end of the pipe still open somewhere?"
    elif [ "$got" != "$want" ]; then
        fail "$name" "got \"$(show "$got")\", want \"$(show "$want")\""
        head -n 3 err.tmp
    elif [ "$st" != "$wantst" ]; then
        fail "$name" "exit status $st, want $wantst"
    else
        pass "$name"
    fi
    rm -f out.tmp err.tmp
}

expect "printf | wc -l counts 3 lines" "3
" 0 printf 'a\nb\nc\n' '|' wc -l
expect "echo | ./upper" "HELLO PIPE
" 0 echo hello pipe '|' ./upper
expect "seq 1 100000 | wc -l: more than a pipe holds at once" "100000
" 0 seq 1 100000 '|' wc -l
expect "true | false: the status is the right side's" "" 1 true '|' false
expect "false | true: the status is the right side's" "" 0 false '|' true
# The shell's own pipe closes every end it does not need, so ls sees only
# the descriptors this script has, plus the one ls opens for the folder.
fds=$(ls /proc/self/fd < /dev/null 2> /dev/null | cat; printf x); fds=${fds%x}
expect "no extra descriptors: ls /proc/self/fd | cat" "$fds" 0 ls /proc/self/fd '|' cat
expect "a left program that does not exist: wc still ends" "0
" 0 nosuchprog '|' wc -l

printf '%d of %d passed\n' "$passed" "$total"
[ "$passed" = "$total" ]
