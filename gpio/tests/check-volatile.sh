#!/usr/bin/env bash
# tests/check-volatile.sh: make test-volatile runs it, after building
# delay-O2.s (delay.c at -O2).
#
# delay() counts in a loop: the lines from the label its branch jumps back
# to, down to that branch. If there is no such loop, gcc removed it. If the
# loop holds no load (lw), gcc kept the counter in a register. Either way
# the delay is not the one the source asks for.

set -u
if [ ! -f delay-O2.s ]; then
  echo "FAIL  volatile: delay-O2.s is missing (make delay-O2.s)"
  exit 1
fi

awk -v fn=delay -f tools/showfunc.awk delay-O2.s | awk '
  /^\.L[0-9]+:/ { label = substr($1, 1, length($1) - 1); start[label] = NR }
  { line[NR] = $0 }
  $1 ~ /^b(eq|ne|lt|ge|ltu|geu|gtu|gt|le|leu|eqz|nez|ltz|gez|gtz|lez)$/ || $1 == "j" {
    n = split($2, ops, ",")
    target = ops[n]
    if (target in start) {
      loads = 0
      for (i = start[target]; i <= NR; i++) if (line[i] ~ /^[ \t]+lw[ \t]/) loads++
      found = 1
    }
  }
  END {
    if (!found) { print "FAIL  volatile: at -O2, delay() has no loop left: gcc removed it, so it waits no time at all (make asm)"; exit 1 }
    if (loads == 0) {
      print "FAIL  volatile: at -O2, the loop in delay() never loads its counter from memory: gcc keeps it in a register (make asm)"
      exit 1
    }
    print "PASS  volatile: at -O2, delay() loads its counter on every turn of the loop"
  }'
