#!/bin/sh
# sweep.sh: run ./tlb at 1, 2, 4, ... 32768 pages.
#   sh sweep.sh          the plain loop
#   sh sweep.sh spread   the touched ints spread over 64 cache sets
# taskset -c 0 keeps every run on CPU 0, as OSTEP's homework asks, so the
# program does not move to another CPU (and its caches) halfway through.
# Each run has a time limit of 60 seconds.
mode=${1:-plain}
if [ "$mode" = plain ]; then
    echo "plain: the first int of each page"
    arg=
elif [ "$mode" = spread ]; then
    echo "spread: page n touched at byte (n % 64) * 64"
    arg=spread
else
    echo "usage: sh sweep.sh [spread]" >&2
    exit 1
fi
p=1
while [ $p -le 32768 ]; do
    timeout 60 taskset -c 0 ./tlb $p $arg || exit 1
    p=$((p * 2))
done
