#!/usr/bin/env bash
# tests/check-gap.sh: make test-gap runs it, after building io-O2.s (io.c at
# -O2, the flags of make asm).
#
# main sleeps with wfi when the ring is empty and the count is shown. If an
# interrupt comes after that check and before the wfi, main sleeps anyway,
# with a byte or a press waiting. So the check and the wfi must run with
# interrupts off: in main, the last mstatus instruction before each wfi
# must clear MIE (csrc, from irq_off), with the check's loads (lw) between
# it and the wfi, and the next one after it must set MIE again (csrs, from
# irq_on). Looking forward, it follows j to its label.

set -u
if [ ! -f io-O2.s ]; then
  echo "FAIL  gap: io-O2.s is missing (make io-O2.s)"
  exit 1
fi

awk -v fn=main -f tools/showfunc.awk io-O2.s | awk '
  { line[NR] = $0 }
  /^\.L[0-9]+:/ { at[substr($1, 1, length($1) - 1)] = NR }
  $1 == "wfi" { w[++nw] = NR }
  END {
    if (nw == 0) { print "FAIL  gap: main has no wfi at -O2: does it still sleep when there is nothing to do? (make asm)"; exit 1 }
    for (k = 1; k <= nw; k++) {
      before = ""; after = ""; loads = 0
      for (i = w[k] - 1; i >= 1; i--) {
        if (line[i] ~ /mstatus/) { before = line[i]; break }
        if (line[i] ~ /^[ \t]+lw[ \t]/) loads++
      }
      # forward, following unconditional jumps (j .L26) to their label
      i = w[k] + 1; n = 0
      while (i <= NR && n < 1000) {
        if (line[i] ~ /mstatus/) { after = line[i]; break }
        split(line[i], f)
        if (f[1] == "j" && (f[2] in at)) i = at[f[2]]; else i++
        n++
      }
      split(before, b); split(after, a)
      if (b[1] !~ /^csrr?ci?$/) {
        print "FAIL  gap: in main, interrupts are still on when the ring is checked before the wfi: an interrupt in between is handled, but main then sleeps anyway. Use irq_off(); check; wfi(); irq_on(). (make asm)"
        exit 1
      }
      if (loads == 0) {
        print "FAIL  gap: in main, interrupts go off only after the ring is checked, just before the wfi: the gap between the check and the wfi is still open. Call irq_off() before the check. (make asm)"
        exit 1
      }
      if (a[1] !~ /^csrr?si?$/) {
        print "FAIL  gap: in main, interrupts are off before the wfi but never on again after it: call irq_on() after the wfi. (make asm)"
        exit 1
      }
    }
    print "PASS  gap: in main, interrupts are off from the check to the wfi, and on again after it"
  }'
