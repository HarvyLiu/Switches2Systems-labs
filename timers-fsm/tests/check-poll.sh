#!/usr/bin/env bash
# tests/check-poll.sh: make test-poll runs it, after building wait-O2.s
# (wait.c at -O2).
#
# wait_us() waits in a loop: the lines from the label its branch jumps back
# to, down to that branch. The loop must read the timer again on every turn
# (a load, lw: MTIME_LO is volatile) and measure with elapsed() (a call),
# which stays right when the timer wraps around to 0.

set -u
if [ ! -f wait-O2.s ]; then
  echo "FAIL  poll: wait-O2.s is missing (make wait-O2.s)"
  exit 1
fi

awk -v fn=wait_us -f tools/showfunc.awk wait-O2.s | awk '
  /^\.L[0-9]+:/ { label = substr($1, 1, length($1) - 1); start[label] = NR }
  { line[NR] = $0 }
  $1 ~ /^b(eq|ne|lt|ge|ltu|geu|gtu|gt|le|leu|eqz|nez|ltz|gez|gtz|lez)$/ {
    n = split($2, ops, ",")
    target = ops[n]
    if (target in start) {
      loads = 0; calls = 0
      for (i = start[target]; i <= NR; i++) {
        if (line[i] ~ /^[ \t]+lw[ \t]/) loads++
        if (line[i] ~ /^[ \t]+(call|tail|jal)[ \t]+elapsed$/) calls++
      }
      found = 1
    }
  }
  END {
    if (!found) { print "FAIL  poll: no loop found in wait_us() at -O2: it must keep reading MTIME_LO until elapsed() reaches us (make asm)"; exit 1 }
    if (loads == 0) {
      print "FAIL  poll: at -O2, the loop in wait_us() never reads MTIME_LO again: read it inside the loop (make asm)"
      exit 1
    }
    if (calls == 0) {
      print "FAIL  poll: at -O2, the loop in wait_us() never calls elapsed(): measure with elapsed(MTIME_LO, start) (make asm)"
      exit 1
    }
    print "PASS  poll: at -O2, wait_us() reads MTIME_LO and calls elapsed() on every turn of its loop"
  }'
