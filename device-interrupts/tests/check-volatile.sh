#!/usr/bin/env bash
# tests/check-volatile.sh: make test-volatile runs it, after building
# spin-O2.s (tests/spin.c at -O2).
#
# spin() loops until the ring is not empty. The loop is the lines from the
# label its branch jumps back to, down to that branch. If they hold no load
# (lw), gcc loaded head and tail once, before the loop, and the loop can
# never see a key that the handler puts in.

set -u
if [ ! -f spin-O2.s ]; then
  echo "FAIL  volatile: spin-O2.s is missing (make spin-O2.s)"
  exit 1
fi

awk -v fn=spin -f tools/showfunc.awk spin-O2.s | awk '
  /^\.L[0-9]+:/ { label = substr($1, 1, length($1) - 1); start[label] = NR }
  { line[NR] = $0 }
  $1 ~ /^b(eq|ne)$/ {
    n = split($2, ops, ",")
    target = ops[n]
    if (target in start) {
      loads = 0
      for (i = start[target]; i <= NR; i++) if (line[i] ~ /^[ \t]+lw[ \t]/) loads++
      found = 1
    }
  }
  END {
    if (!found) { print "FAIL  volatile: no loop found in spin() (make asm)"; exit 1 }
    if (loads == 0) {
      print "FAIL  volatile: at -O2, spin() loads the ring once, before its loop, and never again: are head and tail volatile? (make asm)"
      exit 1
    }
    print "PASS  volatile: at -O2, spin() loads the ring again on every turn of its loop"
  }'
