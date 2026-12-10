#!/bin/sh
# tests/list.sh: checkpoint 1, make test-list (given). Stops at the first FAIL.
NEED=3 # at least this many times fewer instructions than base/myalloc.c
TRACES="traces/tiny.trace traces/cases.trace traces/random-small.trace traces/stripes.trace traces/grow.trace traces/random-large.trace traces/full.trace"
fail() { echo "FAIL  list: $1 (checkpoint 1)"; exit 1; }

if [ ! -e base/myalloc.c ]; then
  echo "FAIL  setup: no base/myalloc.c yet: run make baseline while myalloc.c is still your 41.2 allocator (README.md, step 2)"
  exit 1
fi

# 1. Every byte comes from arena_grow: no allocator of the C library
# (glibc's __libc_ names included), and no arena_reset, which only the
# driver calls between replays.
if nm -u myalloc.o | awk '{ print $NF }' | grep -q -x arena_reset; then
  fail "myalloc.o calls arena_reset (nm -u myalloc.o): only the driver calls it, between replays; your heap may never shrink"
fi
bad=$(nm -u myalloc.o | awk '{ print $NF }' |
      grep -x -E 'malloc|calloc|realloc|free|reallocarray|aligned_alloc|posix_memalign|memalign|valloc|pvalloc|sbrk|brk|mmap|mmap64|mremap|syscall|__libc_malloc|__libc_calloc|__libc_realloc|__libc_free|__libc_memalign' |
      tr '\n' ' ')
[ -z "$bad" ] || fail "myalloc.o calls ${bad}from the C library (nm -u myalloc.o): take every byte from arena_grow"
echo "PASS  list: myalloc.o calls no malloc, free, sbrk or mmap of the C library (nm -u)"

# 2. Every trace, twice, with my_check after every request, under the sanitizers.
out=$(timeout 600 ./drive-san -c $TRACES 2>&1); st=$?
if [ $st -ne 0 ]; then
  echo "$out" | grep -E '^FAIL|^my_check|runtime error|^SUMMARY' | head -6
  fail "./drive-san -c failed on a trace (the lines above; run it yourself to see the whole table)"
fi
echo "PASS  list: all 7 traces correct, with my_check after every request (AddressSanitizer, UBSan)"

# 3. The list check finds a broken list.
timeout 120 ./test_check || exit 1

# 4. The search really uses the list: count instructions.
rows=$(sh tests/ir.sh) || { echo "$rows" | grep '^FAIL'; fail "instruction counts"; }
echo "$rows" | awk -v need=$NEED '
  { mine += $3; base += $4 }
  END {
    r = base / mine
    line = sprintf("%.1fx fewer instructions than base/myalloc.c (need %dx): %d against %d", r, need, mine, base)
    if (r >= need) { print "PASS  list: " line; exit 0 }
    print "FAIL  list: only " line ": does find_fit walk the list, not every block? And does my_free find where a block goes on the list without walking every block? (checkpoint 1)"; exit 1
  }'
