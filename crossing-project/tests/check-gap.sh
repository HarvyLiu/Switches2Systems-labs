#!/usr/bin/env bash
# tests/check-gap.sh: make test-gap runs it, after building crossing-O2.s
# (crossing.c at -O2, the flags of make asm). The interrupt-io lab's gap
# check, made to follow main's branches: gcc places the crossing's paths in
# an order that is not the order they run in.
#
# main sleeps with wfi when nothing changed and no byte came. If an
# interrupt comes after that check and before the wfi, main sleeps anyway,
# with a state or a byte it has not handled. So the check and the wfi must
# run with interrupts off. Following every path through main at -O2:
#   - no path reaches a wfi while interrupts are on: the last mstatus
#     instruction on the way must clear MIE (csrc, from irq_off);
#   - between that csrc and the wfi, the check loads the shared data (lw,
#     or a call such as ring_get);
#   - every path from the wfi sets MIE again (csrs, from irq_on) before it
#     clears it again, sleeps again or leaves main.

set -u
if [ ! -f crossing-O2.s ]; then
  echo "FAIL  gap: crossing-O2.s is missing (make crossing-O2.s)"
  exit 1
fi

awk -v fn=main -f tools/showfunc.awk crossing-O2.s | grep -v '^[[:space:]]*#' | awk '
  function kind(i,   f) {
    split(line[i], f)
    if (line[i] ~ /^[^ \t]/) return "label"
    if (f[1] == "wfi") return "wfi"
    if (line[i] ~ /mstatus/ && f[1] ~ /^csrr?ci?$/) return "off"
    if (line[i] ~ /mstatus/ && f[1] ~ /^csrr?si?$/ && f[1] != "csrr") return "on"
    if (f[1] == "j") return "j"
    if (f[1] == "ret" || f[1] == "jr" || f[1] == "mret" || f[1] == "tail") return "stop"
    if (f[1] ~ /^b/) return "branch"
    if (f[1] ~ /^l[bhw]u?$/ || f[1] == "call" || f[1] == "jal") return "load"
    return "other"
  }
  function target(i,   f, o, n) {
    split(line[i], f); n = split(f[2], o, ",")
    return (o[n] in at) ? at[o[n]] : 0
  }
  { line[NR] = $0 }
  /^\.L[0-9]+:/ { at[substr($1, 1, length($1) - 1)] = NR }
  $1 == "wfi" { w[++nw] = NR }
  END {
    if (nw == 0) { print "FAIL  gap: main has no wfi at -O2: does it still sleep when nothing changed and no byte came? (make asm)"; exit 1 }
    for (i = 1; i <= NR; i++) k[i] = kind(i)

    # 1. With interrupts on (from the top of main, and after each csrs), no path may reach a wfi.
    sp = 0; stack[++sp] = 1
    for (i = 1; i <= NR; i++) if (k[i] == "on") stack[++sp] = i + 1
    while (sp > 0) {
      i = stack[sp--]
      while (i >= 1 && i <= NR && !(i in seen1)) {
        seen1[i] = 1
        if (k[i] == "wfi") {
          print "FAIL  gap: in main, a path reaches the wfi with interrupts on: an interrupt between the check and the wfi is handled first, and main then sleeps anyway, with news it has not logged. Use irq_off(); check; wfi(); irq_on(). (make asm)"
          exit 1
        }
        if (k[i] == "on" || k[i] == "off" || k[i] == "stop") break
        if (k[i] == "j") { i = target(i); continue }
        if (k[i] == "branch") { t = target(i); if (t) stack[++sp] = t }
        i++
      }
    }

    # 2. From each csrc, every path to a wfi passes a load of the shared data (the check).
    sp = 0
    for (i = 1; i <= NR; i++) if (k[i] == "off") { stack[++sp] = i + 1; ld[sp] = 0 }
    while (sp > 0) {
      i = stack[sp]; l = ld[sp]; sp--
      while (i >= 1 && i <= NR && !((i, l) in seen2)) {
        seen2[i, l] = 1
        if (k[i] == "load") l = 1
        if (k[i] == "wfi" && !l) {
          print "FAIL  gap: in main, interrupts go off only after the check, just before the wfi: the gap between the check and the wfi is still open. Call irq_off() before main looks at cross and the ring. (make asm)"
          exit 1
        }
        if (k[i] == "wfi" || k[i] == "on" || k[i] == "off" || k[i] == "stop") break
        if (k[i] == "j") { i = target(i); continue }
        if (k[i] == "branch") { t = target(i); if (t) { stack[++sp] = t; ld[sp] = l } }
        i++
      }
    }

    # 3. From each wfi, every path sets MIE again before it clears it, sleeps again or leaves main.
    for (n = 1; n <= nw; n++) {
      sp = 0; stack[++sp] = w[n] + 1; delete seen3
      while (sp > 0) {
        i = stack[sp--]
        while (!(i in seen3)) {
          seen3[i] = 1
          if (i < 1 || i > NR || k[i] == "off" || k[i] == "wfi" || k[i] == "stop") {
            print "FAIL  gap: in main, interrupts are off before the wfi but not on again after it: no handler can run, so the light never moves. Call irq_on() right after the wfi. (make asm)"
            exit 1
          }
          if (k[i] == "on") break
          if (k[i] == "j") { i = target(i); continue }
          if (k[i] == "branch") { t = target(i); if (t) stack[++sp] = t }
          i++
        }
      }
    }
    print "PASS  gap: in main, interrupts are off from the check to the wfi, and on again after it"
  }'
