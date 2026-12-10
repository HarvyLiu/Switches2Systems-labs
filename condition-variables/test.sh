#!/bin/sh
# test.sh: run the queue's stress test (stress.c) on your bq.c.
# make test builds ./stress_san (AddressSanitizer and UBSan) and
# ./stress_tsan (ThreadSanitizer) first. Every run has a time limit of 10
# seconds, so a queue where every thread sleeps is reported, not waited for.

passed=0
total=0

pass() { printf 'PASS  %s\n' "$1"; passed=$((passed + 1)); total=$((total + 1)); }
fail() { printf 'FAIL  %s: %s\n' "$1" "$2"; total=$((total + 1)); }

# expect NAME WANT PROG ARGS...: PROG ARGS must print WANT and exit 0.
expect() {
    name=$1; want=$2; shift 2
    timeout 10 "$@" < /dev/null > out.tmp 2> err.tmp
    st=$?
    got=$(cat out.tmp)
    if [ "$st" = 124 ]; then
        fail "$name" "still running after 10 seconds, so some thread sleeps and nobody wakes it. Does each wait have a signal that can end it, on the condition variable it sleeps on?"
    elif grep -q 'BUG: ' err.tmp; then
        fail "$name" "a thread used the ring while it was empty or full. bq_get must wait while the ring is empty, bq_put while it is full, and both must look again after every wake-up (while, not if)"
    elif grep -q 'ThreadSanitizer' err.tmp; then
        fail "$name" "ThreadSanitizer reported a data race:"
        grep -m 3 -E 'WARNING|#0' err.tmp
    elif grep -q -E 'AddressSanitizer|runtime error' err.tmp; then
        fail "$name" "a sanitizer stopped the program:"
        head -n 3 err.tmp
    elif [ "$got" != "$want" ] || [ "$st" != 0 ]; then
        fail "$name" "got \"$got\" (exit $st), want \"$want\""
        head -n 3 err.tmp
    else
        pass "$name"
    fi
    rm -f out.tmp err.tmp
}

ok() { echo "$1 producers, $2 consumers, $(($1 * $3)) items in, $(($1 * $3)) out: none lost, none twice, in order"; }

expect "one thread: 5 in, the same 5 out" "1 2 3 4 5" ./stress_san one
expect "1 producer, 1 consumer, 100000 items" "$(ok 1 1 100000)" ./stress_san 1 1 100000
expect "1 producer, 4 consumers" "$(ok 1 4 50000)" ./stress_san 1 4 50000
expect "4 producers, 1 consumer" "$(ok 4 1 20000)" ./stress_san 4 1 20000
expect "4 producers, 4 consumers" "$(ok 4 4 20000)" ./stress_san 4 4 20000
# setarch -R turns address randomization off for this one run: this
# kernel randomizes more than this ThreadSanitizer expects (races chapter).
expect "ThreadSanitizer, 2 producers, 2 consumers: no data race" "$(ok 2 2 5000)" setarch -R ./stress_tsan 2 2 5000

printf '%d of %d passed\n' "$passed" "$total"
[ "$passed" = "$total" ]
