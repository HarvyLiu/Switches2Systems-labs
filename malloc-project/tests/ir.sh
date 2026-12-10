#!/bin/sh
# tests/ir.sh: instructions inside one_request (your my_malloc, my_free and
# my_realloc, and all they call), counted by callgrind on each generated
# trace, for ./drive (yours) and ./drive-base (base/myalloc.c). Prints one
# line per trace: name, requests, your count, the baseline's count.
# (given; run by tests/list.sh and tests/score.sh)
ir() { # ir BINARY TRACE: the count, or nothing if the replay failed
  out=$(timeout 300 valgrind --tool=callgrind --callgrind-out-file=/dev/null \
        --toggle-collect=one_request "./$1" -s "$2" 2>&1) || return 1
  echo "$out" | sed -n 's/.*Collected : //p'
}
for t in random-small stripes grow random-large full; do
  f=traces/$t.trace
  n=$(grep -c -v '^#' "$f")
  mine=$(ir drive "$f") || { echo "FAIL  $f: ./drive -s $f failed under callgrind (a request returned NULL, or it crashed)"; exit 1; }
  base=$(ir drive-base "$f") || { echo "FAIL  $f: ./drive-base -s $f failed under callgrind (is base/myalloc.c your working 41.2 allocator?)"; exit 1; }
  echo "$t.trace $n $mine $base"
done
