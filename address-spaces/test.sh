#!/bin/sh
# test.sh: run the sanitizer builds of samevar and heapvar (make test builds
# them as samevar_san and heapvar_san) and check what they print. Every run
# has a time limit of 10 seconds, and gets < /dev/null.
#
# The addresses change from run to run, so the test never checks a value.
# It checks the property: the child's line and the parent's line show the
# same address, the child sees 200 and the parent still sees 100.

passed=0
total=0

pass() { printf 'PASS  %s\n' "$1"; passed=$((passed + 1)); total=$((total + 1)); }
fail() { printf 'FAIL  %s: %s\n' "$1" "$2"; total=$((total + 1)); }

# check NAME PROG ADDR_NAME VALUE_NAME
#   PROG must print exactly two lines,
#     child:  ADDR_NAME = 0x..., VALUE_NAME = 200
#     parent: ADDR_NAME = 0x..., VALUE_NAME = 100
#   with the same address on both, and exit 0.
check() {
    name=$1; prog=$2; an=$3; vn=$4
    timeout 10 "$prog" < /dev/null > out.tmp 2> err.tmp
    st=$?
    child=$(sed -n 1p out.tmp)
    parent=$(sed -n 2p out.tmp)
    lines=$(wc -l < out.tmp)
    ca=$(printf '%s\n' "$child" | sed -n "s/^child:  $an = \(0x[0-9a-f]*\), $vn = 200\$/\1/p")
    pa=$(printf '%s\n' "$parent" | sed -n "s/^parent: $an = \(0x[0-9a-f]*\), $vn = 100\$/\1/p")
    if [ "$st" = 124 ]; then
        fail "$name" "still running after 10 seconds"
    elif [ "$st" != 0 ]; then
        fail "$name" "exit status $st, want 0"
        head -n 5 err.tmp
    elif [ "$lines" != 2 ]; then
        fail "$name" "printed $lines line(s), want 2 (the child's line, then the parent's)"
    elif [ -z "$ca" ]; then
        fail "$name" "first line is \"$child\", want \"child:  $an = 0x..., $vn = 200\""
    elif [ -z "$pa" ]; then
        fail "$name" "second line is \"$parent\", want \"parent: $an = 0x..., $vn = 100\""
    elif [ "$ca" != "$pa" ]; then
        fail "$name" "the child printed $ca and the parent $pa, want the same address"
    else
        pass "$name: the same address on both lines, and two different values"
    fi
    rm -f out.tmp err.tmp
}

check samevar ./samevar_san '&value' value
check heapvar ./heapvar_san p '\*p'

printf '%d of %d passed\n' "$passed" "$total"
[ "$passed" = "$total" ]
