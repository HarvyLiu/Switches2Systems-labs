#!/bin/sh
# tests/replace.sh: checkpoint 4 (given). Runs hello and grow, which make
# built with your replace.c on the sbrk arena (no sanitizers), and checks
# their output and the call log they print to stderr.
T=$(mktemp -d) || exit 2
trap 'rm -rf "$T"' EXIT

fail() {
    echo "FAIL  replace: $1 (checkpoint 4)"
    exit 1
}
pass() { echo "PASS  replace: $1"; }

# run PROG: stdout to $T/PROG.out, stderr to $T/PROG.log
run() {
    timeout 20 "./$1" > "$T/$1.out" 2> "$T/$1.log"
    st=$?
    if [ $st -ne 0 ]; then
        echo "--- ./$1 printed:"; cat "$T/$1.out" "$T/$1.log" | head -20
        fail "./$1 ended with exit status $st, want 0"
    fi
}
# has PROG LINE: PROG's stdout has exactly this line.
has() {
    grep -qxF -- "$2" "$T/$1.out" || {
        echo "--- ./$1 printed:"; cat "$T/$1.out"
        fail "./$1 did not print the line: $2"
    }
}

run hello
log=$(tail -n 1 "$T/hello.log")
[ "$log" = "calls: (0 in all)" ] &&
    fail "hello never called your malloc: write malloc, free, calloc and realloc in replace.c"
has hello "hello 42"
has hello "own malloc, from our heap: yes, 16-aligned: yes"
has hello "my_check: 0 problems"
echo "$log" | grep -Eq '^calls: m[0-9]+ m20 r200 f \(4 in all\)$' ||
    fail "hello's log is \"$log\", want calls: m<stdout's buffer> m20 r200 f (4 in all)"
pass "hello runs on your malloc: $log"

run grow
has grow "sum of 0..99999: 4999950000"
has grow "strings intact: 1000 of 1000"
has grow "600000 bytes after free, heap grew: no"
has grow "my_check: 0 problems"
log=$(tail -n 1 "$T/grow.log")
n=$(echo "$log" | sed -n 's/.*(\([0-9]*\) in all)$/\1/p')
[ -n "$n" ] && [ "$n" -ge 2000 ] ||
    fail "grow's log is \"$log\": want at least 2000 calls (its strdup and free calls)"
pass "grow runs on your malloc: realloc to 100000 ints, 1000 strdup, $n calls"
