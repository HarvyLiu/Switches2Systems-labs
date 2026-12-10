#!/bin/sh
# test.sh: check the locks in lock.c. make test builds ./count_san (with
# AddressSanitizer and UBSan) and ./count_tsan (with ThreadSanitizer) first.
#
# For each lock, ThreadSanitizer must find no data race, and then five runs
# of 1,000,000 adds per thread must all print the right total. A wrong total
# can be luck either way, so the totals are only checked once
# ThreadSanitizer is happy. Every run has a time limit (timeout).
#
# ThreadSanitizer runs as "setarch -R ./count_tsan": this Ubuntu kernel
# randomizes addresses more than this ThreadSanitizer expects, and
# setarch -R turns that off for the one program (see the races chapter).

SAN=${SAN:-./count_san}
TSAN=${TSAN:-./count_tsan}
passed=0
total=0

pass() { printf 'PASS  %s\n' "$1"; passed=$((passed + 1)); total=$((total + 1)); }
fail() { printf 'FAIL  %s: %s\n' "$1" "$2"; total=$((total + 1)); }

# tsan MODE: run ThreadSanitizer on MODE. Sets tsan_result to clean, race,
# hang or error (and prints the reason for error).
tsan() {
    timeout 30 setarch -R "$TSAN" "$1" 100000 < /dev/null > out.tmp 2>&1
    st=$?
    if [ "$st" = 124 ]; then
        tsan_result=hang
    elif grep -q 'ThreadSanitizer: data race' out.tmp; then
        tsan_result=race
    elif [ "$st" != 0 ]; then
        tsan_result=error
        head -n 3 out.tmp
    else
        tsan_result=clean
    fi
    rm -f out.tmp
}

# totals MODE: five runs of the sanitizer build, each must print the right line.
totals() {
    want="$1: counter = 2000000 (expected 2000000)"
    for i in 1 2 3 4 5; do
        got=$(timeout 30 "$SAN" "$1" 1000000 < /dev/null 2>&1)
        st=$?
        if [ "$st" = 124 ]; then
            fail "$1: five runs, every total right" "run $i was still running after 30 seconds. Either $1_unlock does not free the lock, or $1_lock waits in a loop that never sees it change (take the lock in one atomic step, as __atomic_exchange_n does)"
            return
        elif [ "$got" != "$want" ]; then
            fail "$1: five runs, every total right" "run $i printed \"$got\""
            return
        fi
    done
    pass "$1: five runs, every total right"
}

# check MODE: the race check, then the totals.
check() {
    tsan "$1"
    case $tsan_result in
        clean) pass "$1: ThreadSanitizer finds no data race"; totals "$1" ;;
        race)  fail "$1: ThreadSanitizer finds no data race" "it reported a data race. Does $1_lock really lock?"
               fail "$1: five runs, every total right" "not checked while there is a data race" ;;
        hang)  fail "$1: ThreadSanitizer finds no data race" "still running after 30 seconds. Either $1_unlock does not free the lock, or $1_lock waits in a loop that never sees it change (take the lock in one atomic step, as __atomic_exchange_n does)"
               fail "$1: five runs, every total right" "not checked" ;;
        *)     fail "$1: ThreadSanitizer finds no data race" "count_tsan did not run (see the lines above)"
               fail "$1: five runs, every total right" "not checked" ;;
    esac
}

# No lock at all: ThreadSanitizer must report the race. If it does not, the
# tool itself is not working here, and the other checks mean little.
tsan none
case $tsan_result in
    race) pass "none: ThreadSanitizer reports the race with no lock" ;;
    *)    fail "none: ThreadSanitizer reports the race with no lock" "it did not ($tsan_result). Does setarch -R ./count_tsan none 1000 run?" ;;
esac

check mutex
check spin

printf '%d of %d passed\n' "$passed" "$total"
[ "$passed" = "$total" ]
