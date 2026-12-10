#!/bin/bash
# check.sh: runs the checkpoints named on the command line, in order, and
# stops at the first one that fails (make test runs all four).
#
#   bash tests/check.sh split free merge best
#
# Each checkpoint is one run of ./test_flist, under a time limit (a free
# list that loops would otherwise never end). Checkpoint 2 also checks that
# fl_free stops at its assert for a pointer fl_alloc never returned, and for
# a pointer freed twice: the run must end with an "Assertion" message and
# abort (exit status 134).

cd "$(dirname "$0")/.." || exit 2

run() {
    timeout 20 ./test_flist "$1"
    st=$?
    if [ $st -eq 124 ]; then
        echo "FAIL  $1: ./test_flist $1 did not finish in 20 seconds (does a loop over the free list never end?)"
    fi
    return $st
}

# must_abort NAME TEST: ./test_flist NAME must stop at the assert.
must_abort() {
    out=$(timeout 20 ./test_flist "$1" 2>&1)
    st=$?
    if [ $st -eq 134 ] && printf '%s\n' "$out" | grep -q 'Assertion'; then
        echo "PASS  free: $2 stops at the assert in fl_free"
        return 0
    fi
    if [ $st -eq 1 ] && printf '%s\n' "$out" | grep -q '^FAIL'; then
        printf '%s\n' "$out" | grep '^FAIL'
    elif [ $st -eq 134 ]; then
        printf '%s\n' "$out" | tail -n 20
        echo "FAIL  free: $2 aborted (exit status 134) without an \"Assertion ... failed\" line: check the magic with assert() (checkpoint 2, fl_free)"
    else
        printf '%s\n' "$out" | tail -n 20
        echo "FAIL  free: $2 must stop at an assert on the magic (exit status 134); it ended with exit status $st (checkpoint 2, fl_free)"
    fi
    return 1
}

for cp in "$@"; do
    run "$cp" || exit 1
    if [ "$cp" = free ]; then
        must_abort badfree "fl_free(p + 32), a pointer fl_alloc never returned," || exit 1
        must_abort doublefree "fl_free(p) twice" || exit 1
    fi
done
echo "All checks passed: $*"
