#!/usr/bin/env bash
# tests/check-poll.sh: make test-poll runs it, after building uart-O2.s
# (uart.c at -O2).
#
# uart_putc() and uart_getc() each wait in a loop: the lines from the label
# its branch jumps back to, down to that branch. The loop must read
# UART_LSR again on every turn (a byte load, lbu: UART_LSR is volatile).
# uart_putc() must then store to THR (sb) after its loop, and uart_getc()
# must load RBR after its loop.

set -u
if [ ! -f uart-O2.s ]; then
  echo "FAIL  poll: uart-O2.s is missing (make uart-O2.s)"
  exit 1
fi

# check_loop <function> <what it waits for> <the instruction after the loop> <what that is>
check_loop() {
  awk -v fn="$1" -f tools/showfunc.awk uart-O2.s | awk -v fn="$1" -v flag="$2" -v after="$3" -v afterwhat="$4" '
    /^\.L[0-9]+:/ { label = substr($1, 1, length($1) - 1); start[label] = NR }
    { line[NR] = $0 }
    $1 ~ /^b(eq|ne|lt|ge|ltu|geu|gtu|gt|le|leu|eqz|nez|ltz|gez|gtz|lez)$/ {
      n = split($2, ops, ",")
      target = ops[n]
      if (target in start && !found) {
        loads = 0
        for (i = start[target]; i <= NR; i++) if (line[i] ~ /^[ \t]+lb(u)?[ \t]/) loads++
        found = 1; loopend = NR
      }
    }
    END {
      if (!found) { printf "FAIL  poll: no loop found in %s() at -O2: it must keep reading UART_LSR until %s is set (make asm)\n", fn, flag; exit 1 }
      if (loads == 0) { printf "FAIL  poll: at -O2, the loop in %s() never reads UART_LSR again: read it inside the loop (make asm)\n", fn; exit 1 }
      seen = 0
      for (i = loopend + 1; i <= NR; i++) if (line[i] ~ ("^[ \t]+" after "[ \t]")) seen = 1
      if (!seen) { printf "FAIL  poll: at -O2, %s() never %s after its loop (make asm)\n", fn, afterwhat; exit 1 }
      printf "PASS  poll: at -O2, %s() reads UART_LSR on every turn of its loop until %s is set, then %s\n", fn, flag, afterwhat
    }'
}

check_loop uart_putc LSR_THRE "sb" "stores to UART_THR"; p=$?
check_loop uart_getc LSR_DR "lbu" "reads UART_RBR"; g=$?
[ $p -eq 0 ] && [ $g -eq 0 ]
