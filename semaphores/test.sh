#!/bin/sh
# test.sh: run the tests in test.c, one per run, each with a time limit of
# 10 seconds, so a deadlock is reported instead of hanging the test.
# make test builds ./test_san (AddressSanitizer and UBSan) and ./test_tsan
# (ThreadSanitizer), then runs this script.
#
# ThreadSanitizer runs as `setarch -R ./test_tsan`: this kernel randomizes
# addresses more than this TSan version expects, and setarch -R turns the
# randomization off for that one run.

SAN=${SAN:-./test_san}
TSAN=${TSAN:-./test_tsan}
passed=0
total=0

pass() { printf 'PASS  %s\n' "$1"; passed=$((passed + 1)); total=$((total + 1)); }
fail() { printf 'FAIL  %s: %s\n' "$1" "$2"; total=$((total + 1)); }

# check NAME HINT COMMAND...: the command must print "ok" and exit 0 within
# 10 seconds. HINT is what a run that is still going after 10 s suggests.
check() {
    name=$1; hint=$2; shift 2
    timeout 10 "$@" < /dev/null > out.tmp 2> err.tmp
    st=$?
    if grep -q '^WARNING: ThreadSanitizer:' err.tmp; then
        fail "$name" "$(grep -m 1 '^WARNING: ThreadSanitizer:' err.tmp | sed 's/ (pid=[0-9]*)//')"
    elif [ "$st" = 124 ]; then
        fail "$name" "still running after 10 seconds. $hint"
    elif grep -q 'ERROR: AddressSanitizer\|runtime error' err.tmp; then
        fail "$name" "$(grep -m 1 'ERROR: AddressSanitizer\|runtime error' err.tmp)"
    elif [ "$st" = 0 ] && [ "$(cat out.tmp)" = ok ]; then
        pass "$name"
    elif [ -s out.tmp ]; then
        fail "$name" "$(head -n 1 out.tmp)"
    else
        fail "$name" "exit status $st, $(head -n 1 err.tmp)"
    fi
    rm -f out.tmp err.tmp
}

check "one thread: put 1 2 3, get 1 2 3" "" \
    "$SAN" order
check "an empty buffer: get waits for a put" "Does sbuf_get wait for full?" \
    "$SAN" waits-empty
check "a full buffer: put waits for a get" "Does sbuf_put wait for empty?" \
    "$SAN" waits-full
check "1 producer, 1 consumer, 1 slot, 100000 items" "Is the mutex inside the waits for empty and full?" \
    "$SAN" stress 1 1 100000 1
check "4 producers, 4 consumers, 4 slots, 20000 items each" "Is the mutex inside the waits for empty and full?" \
    "$SAN" stress 4 4 20000 4
check "ThreadSanitizer: 2 producers, 2 consumers, 2 slots" "Is the mutex inside the waits for empty and full?" \
    setarch -R "$TSAN" stress 2 2 2000 2
check "bank: 1 thread, 5 accounts, 100000 transfers" "" \
    "$SAN" bank-many 1 100000
# A deadlock needs bad luck in the timing, so a run can pass by luck.
# ThreadSanitizer remembers the order in which each thread took the locks,
# and warns when two threads took the same two locks in opposite orders,
# even on a run that did not get stuck.
check "ThreadSanitizer: bank, 0->1 and 1->0" "Do two transfers lock the same two accounts in opposite orders?" \
    setarch -R "$TSAN" bank-opposite 20000
check "ThreadSanitizer: bank, 4 threads, 5 accounts" "Do two transfers lock the same two accounts in opposite orders?" \
    setarch -R "$TSAN" bank-many 4 20000

printf '%d of %d passed\n' "$passed" "$total"
[ "$passed" = "$total" ]
