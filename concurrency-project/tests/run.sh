#!/bin/sh
# tests/run.sh: the checks of make test, in three checkpoints. Every run has
# a time limit of 10 seconds (timeout), so a queue that waits forever is
# reported instead of hanging the test. make test builds every program
# first: the _san ones with AddressSanitizer and UBSan, tiles_tsan with
# ThreadSanitizer.

LIMIT=10
passed=0
total=0
pass() { printf 'PASS  %s\n' "$1"; passed=$((passed + 1)); total=$((total + 1)); }
fail() { printf 'FAIL  %s\n' "$1"; total=$((total + 1)); }

# check PROGRAM NAME: one check of a test program, which prints its own
# PASS or FAIL line.
check() {
    timeout $LIMIT "$1" "$2" > out.tmp 2>&1
    st=$?
    if [ $st = 124 ]; then
        fail "$1 $2: still running after $LIMIT seconds (a deadlock, or a lost wakeup?)"
    elif head -n 1 out.tmp | grep -q '^PASS  '; then
        head -n 1 out.tmp
        passed=$((passed + 1)); total=$((total + 1))
    else
        if head -n 1 out.tmp | grep -q '^FAIL  '; then head -n 1 out.tmp; total=$((total + 1))
        else fail "$1 $2: exit status $st, and no PASS line"; fi
        sed -n '2,6p' out.tmp
    fi
    rm -f out.tmp
}

echo "-- checkpoint 1: the queue"
for c in fifo wrap closed take-waits put-waits close-wakes many; do check ./test_queue_san $c; done

echo "-- checkpoint 2: the workers"
for c in one four invert small-queue more-workers; do check ./test_pool_san $c; done

echo "-- checkpoint 3: the stress test"
for c in right lost twice picture; do check ./test_check_san $c; done

# Your queue, 200 rounds: every round must pass your check.
timeout $LIMIT ./tiles_san 37 23 4 4 200 > out.tmp 2>&1
st=$?
if [ $st = 124 ]; then fail "200 rounds of your queue: still running after $LIMIT seconds (a deadlock, or a lost wakeup?)"
elif [ $st = 0 ]; then pass "200 rounds with your queue: $(sed -n 's/^PASS  //p' out.tmp)"
else fail "200 rounds with your queue: $(head -n 1 out.tmp | sed 's/^FAIL  //')"; sed -n '2,6p' out.tmp; fi

# The broken queue, with your workers and your check: the check must catch it.
# On a machine with one CPU the bad order is rarer, so a run of 200 rounds
# that passes is tried again, up to 3 runs in all.
for try in 1 2 3; do
    timeout $LIMIT ./tiles_nolock_san 37 23 4 4 200 > out.tmp 2>&1
    st=$?
    [ $st = 0 ] || break
done
if [ $st = 1 ] && grep -q '^FAIL  round ' out.tmp; then
    pass "your stress test catches queue_nolock.c: $(sed -n 's/^FAIL  //p' out.tmp | head -n 1)"
elif [ $st = 0 ]; then fail "your stress test passed queue_nolock.c, a queue that takes without the lock. Does check_round look at every count?"
elif [ $st = 124 ]; then fail "queue_nolock.c: still running after $LIMIT seconds"
else fail "queue_nolock.c: exit status $st, want 1 and a FAIL line from check_round"; sed -n '1,6p' out.tmp; fi

# ThreadSanitizer, 20 rounds. setarch -R turns off address randomization for
# this one run: on this kernel, TSan stops at once without it.
timeout $LIMIT setarch -R ./tiles_tsan 37 23 4 4 20 > out.tmp 2>&1
st=$?
if [ $st = 0 ] && ! grep -q 'ThreadSanitizer' out.tmp; then pass "ThreadSanitizer, 20 rounds: no data race"
elif [ $st = 124 ]; then fail "ThreadSanitizer: still running after $LIMIT seconds"
elif grep -q 'WARNING: ThreadSanitizer' out.tmp; then
    fail "ThreadSanitizer found a data race. Its report starts:"
    grep -m 1 -A 8 'WARNING: ThreadSanitizer' out.tmp
elif [ $st = 1 ] && grep -q '^FAIL  round ' out.tmp; then
    fail "ThreadSanitizer saw no race, but a round failed: $(sed -n 's/^FAIL  //p' out.tmp | head -n 1)"
elif grep -q 'setarch' out.tmp; then fail "setarch -R was not allowed here: $(head -n 1 out.tmp)"
else fail "ThreadSanitizer run: exit status $st"; sed -n '1,6p' out.tmp; fi
rm -f out.tmp

printf '%d of %d passed\n' "$passed" "$total"
if [ "$passed" = "$total" ]; then echo "All tests passed."; else exit 1; fi
