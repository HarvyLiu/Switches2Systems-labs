#!/bin/bash
# check-padded.sh: run ./padded under cachegrind with the course's pinned
# caches (D1: 32 KiB, 8-way, 64-byte lines) and check four things: the sum
# is still cols1024's, the loop still reads every pixel one at a time, the
# D1 read misses are far below one per pixel, and PITCH is more than 1024
# (so the fix is the padding, not a new loop order).
# cachegrind counts only the column loop, between START and STOP.
# make test runs it.

want_sum="sum 167510016"
want_reads=262144   # 256 rows x 1024 pixels, one read each
limit=20000

out=$(./padded)
if [[ "$out" != *"$want_sum" ]]; then
    echo "FAIL  sum: got \"$out\", want it to end in \"$want_sum\" (sum only the 1024 real pixels of each row)"
    exit 1
fi
echo "PASS  sum is the same as cols1024's"

report=$(valgrind --tool=cachegrind --cache-sim=yes --instr-at-start=no --cachegrind-out-file=/dev/null \
    --I1=32768,8,64 --D1=32768,8,64 --LL=8388608,16,64 ./padded 2>&1 >/dev/null)
refs=$(grep 'D refs' <<<"$report" | sed -E 's/.*\( *([0-9,]+) rd.*/\1/' | tr -d ,)
line=$(grep 'D1  misses' <<<"$report")
reads=$(sed -E 's/.*\( *([0-9,]+) rd.*/\1/' <<<"$line" | tr -d ,)
if [[ -z "$reads" || ! "$reads" =~ ^[0-9]+$ || ! "$refs" =~ ^[0-9]+$ ]]; then
    echo "FAIL  cachegrind: no D refs or D1 misses line (is valgrind installed?)"
    exit 1
fi
if (( refs < want_reads || refs > want_reads + 100 )); then
    echo "FAIL  D refs: $refs reads, want about $want_reads, one per pixel (keep the column loop as it was)"
    exit 1
fi
echo "PASS  D refs: $refs reads, one per pixel"
if (( reads >= limit )); then
    echo "FAIL  D1 read misses: $reads, want fewer than $limit (the column's lines still crowd into a few sets)"
    exit 1
fi
echo "PASS  D1 read misses: $reads, fewer than $limit"
pitch=$(sed -nE 's/.*pitch ([0-9]+):.*/\1/p' <<<"$out")
if [[ -z "$pitch" ]] || (( pitch <= 1024 )); then
    echo "FAIL  pitch: got ${pitch:-none}, want more than 1024 (change PITCH, not the loops)"
    exit 1
fi
echo "PASS  pitch $pitch is more than 1024"

echo "All tests passed."
