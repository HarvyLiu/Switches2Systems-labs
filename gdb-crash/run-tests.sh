#!/bin/bash
# make test runs this. Each program must print exactly what it should and
# exit with status 0. A status of 139 means the program crashed with a
# segmentation fault.

failures=0

check() {   # check PROGRAM EXPECTED-OUTPUT
    local out status
    out=$(./"$1" 2>/dev/null)
    status=$?
    if [ "$status" -ne 0 ]; then
        echo "FAIL  $1: exit status $status"
        failures=$((failures + 1))
    elif [ "$out" != "$2" ]; then
        echo "FAIL  $1: wrong output. It printed:"
        echo "$out"
        failures=$((failures + 1))
    else
        echo "PASS  $1"
    fi
}

check winner "x = 3, y = 10
s = 4, t = 4"
check factorial "5! = 120
1! = 1
0! = 1"

if [ "$failures" -ne 0 ]; then
    echo "$failures failed"
    exit 1
fi
echo "All passed"
