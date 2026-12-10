#!/bin/sh
# test.sh: the races lab's tests (make test runs it). Every run has a time
# limit (timeout), so a program that hangs is reported instead of hanging
# the tests. Totals from a race change from run to run, so the tests check
# properties ("below the expected total at least once"), never digits.

passed=0
total=0

pass() { printf 'PASS  %s\n' "$1"; passed=$((passed + 1)); total=$((total + 1)); }
fail() { printf 'FAIL  %s: %s\n' "$1" "$2"; total=$((total + 1)); }

# 1. race.c, as given, loses updates: at n = 10,000,000 per thread, at least
#    one of 5 runs prints a total below 20000000.
lost=0
for i in 1 2 3 4 5; do
    out=$(timeout 30 ./race 10000000 2>&1)
    case "$out" in
        "counter = 20000000 (expected 20000000)") ;;
        "counter = "*) lost=$((lost + 1)) ;;
    esac
done
if [ "$lost" -gt 0 ]; then
    pass "race loses updates in at least 1 of 5 runs"
else
    fail "race loses updates in at least 1 of 5 runs" "all 5 runs were right. Is ./race built from the race.c you were given?"
fi

# 2. ThreadSanitizer finds no data race in split. setarch -R turns off
#    address randomization for this one run, which this TSan needs on
#    kernels that randomize more than it expects.
timeout 60 setarch -R ./split_tsan 100000 > out.tmp 2> tsan.txt
st=$?
if [ "$st" = 124 ]; then
    fail "no data race under ThreadSanitizer" "still running after 60 seconds"
elif grep -q 'FATAL: ThreadSanitizer' tsan.txt; then
    fail "no data race under ThreadSanitizer" "TSan could not start: $(grep -m 1 FATAL tsan.txt)"
elif grep -q 'failed to set personality' tsan.txt; then
    fail "no data race under ThreadSanitizer" "setarch -R is not allowed here: $(head -n 1 tsan.txt)"
elif grep -q 'WARNING: ThreadSanitizer: data race' tsan.txt; then
    fail "no data race under ThreadSanitizer" "it reported one. Read tsan.txt: which variable do both threads write?"
elif [ "$st" != 0 ]; then
    fail "no data race under ThreadSanitizer" "exit status $st, see tsan.txt"
else
    pass "no data race under ThreadSanitizer"
    rm -f tsan.txt
fi

# 3. split (the AddressSanitizer and UBSan build) prints the right total.
#    run_split N: run ./split_san N; sets why to "" if it printed exactly
#    "total = 2N (expected 2N)" and exited 0, else to what went wrong.
run_split() {
    want="total = $(($1 * 2)) (expected $(($1 * 2)))"
    timeout 30 ./split_san "$1" > out.tmp 2> err.tmp
    st=$?
    got=$(cat out.tmp)
    why=
    if [ "$st" = 124 ]; then
        why="still running after 30 seconds"
    elif [ "$got" != "$want" ]; then
        why="got \"$got\", want \"$want\""
    elif [ "$st" != 0 ]; then
        why="exit status $st, want 0"
    fi
}

# expect N NAME
expect() {
    run_split "$1"
    if [ -z "$why" ]; then pass "$2"; else fail "$2" "$why"; head -n 3 err.tmp; fi
}

expect 0 "split 0 counts nothing"
expect 1000 "split 1000 totals 2000"
ok=0
for i in 1 2 3 4 5; do
    run_split 10000000
    [ -z "$why" ] && ok=$((ok + 1))
done
if [ "$ok" = 5 ]; then
    pass "split 10000000 totals 20000000 in 5 of 5 runs"
else
    fail "split 10000000 totals 20000000 in 5 of 5 runs" "a wrong total in at least one run. Does each thread write only its own slot?"
fi
rm -f out.tmp err.tmp

printf '%d of %d passed\n' "$passed" "$total"
[ "$passed" = "$total" ]
