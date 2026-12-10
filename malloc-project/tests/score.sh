#!/bin/sh
# tests/score.sh: checkpoint 2, the final, make score (given).
UTIL=68 # mean peak utilization over the five generated traces, at least (%)
NEED=5  # at least this many times fewer instructions than base/myalloc.c
GEN="traces/random-small.trace traces/stripes.trace traces/grow.trace traces/random-large.trace traces/full.trace"
fail() { echo "FAIL  score: $1 (checkpoint 2)"; exit 1; }

if [ ! -e base/myalloc.c ]; then
  echo "FAIL  setup: no base/myalloc.c yet: run make baseline while myalloc.c is still your 41.2 allocator (README.md, step 2)"
  exit 1
fi

# Correct on every trace, with my_check after every request.
out=$(timeout 600 ./drive-san -c traces/tiny.trace traces/cases.trace 2>&1) &&
util=$(timeout 600 ./drive-san -c $GEN 2>&1) || {
  printf '%s\n%s\n' "$out" "$util" | grep -E '^FAIL|^my_check|runtime error|^SUMMARY' | head -6
  fail "./drive-san -c failed on a trace (make test-list first)"
}

# Instructions, yours and the baseline's, per trace.
rows=$(sh tests/ir.sh) || { echo "$rows" | grep '^FAIL'; fail "instruction counts"; }

# One table: utilization from the driver, counts from callgrind.
printf '%s\n' "$util" "--" "$rows" | awk -v um=$UTIL -v need=$NEED '
  $1 == "--" { counts = 1; next }
  !counts && $1 ~ /\.trace$/ { u[$1] = $4 }
  counts {
    name[++n] = $1; req[n] = $2; mine[n] = $3; base[n] = $4
  }
  END {
    printf "%-18s %8s %7s %12s %12s %7s\n", "trace", "requests", "util", "yours Ir", "41.2 Ir", "fewer"
    for (i = 1; i <= n; i++) {
      x = u[name[i]]; sub("%", "", x)
      if (x + 0 > 100) over = 1
      su += x; sr += req[i]; sm += mine[i]; sb += base[i]
      printf "%-18s %8d %6.1f%% %12d %12d %6.1fx\n", name[i], req[i], x, mine[i], base[i], base[i] / mine[i]
    }
    mu = su / n; r = sb / sm
    printf "%-18s %8d %6.1f%% %12d %12d %6.1fx\n", "all (mean util)", sr, mu, sm, sb, r
    if (over) { print "FAIL  score: a utilization above 100% is not possible: the heap must never shrink (checkpoint 2)"; exit 1 }
    ok = (mu >= um && r >= need)
    printf "%s  score: mean utilization %.1f%% (need %d%%), %.1fx fewer instructions than base/myalloc.c (need %dx)%s\n",
      ok ? "PASS" : "FAIL", mu, um, r, need, ok ? "" : " (checkpoint 2)"
    exit ok ? 0 : 1
  }'
