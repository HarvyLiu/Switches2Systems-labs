#!/usr/bin/env bash
# tests/check.sh: the tests of the file-systems lab. make runs them:
#   make test-layout     layout    ./xv6sb: the layout from the superblock
#   make test-ls         ls        ./xv6ls fs.bin /
#   make test-cat        cat       ./xv6cat on files in the root (direct blocks)
#   make test-indirect   indirect  ./xv6cat on usertests (the indirect block)
#   make test-paths      paths     subdirectories, a hard link, a 14-byte name,
#                                  a file with scattered blocks, missing paths
#   make test            all five
# Directly: bash tests/check.sh layout ls cat indirect paths
#
# images/fs.bin is a real xv6 fs.img: mkfs made it, then one boot of xv6
# (QEMU 8.2.2) ran the commands README.md lists. What the tests expect
# comes from that same run: tests/expected/layout.txt holds mkfs's own
# nmeta line, the tests/expected/ls-*.txt files what xv6's own ls printed,
# and tests/files/ the host files mkfs copied into the image (README and
# user/_usertests).

set -u
TIMEOUT=10
IMG=images/fs.bin
# A sanitizer report exits 3, so it is not taken for an ordinary failure.
export ASAN_OPTIONS=exitcode=3 UBSAN_OPTIONS=exitcode=3:print_stacktrace=1

passed=0
failed=0
pass() { echo "PASS  $1"; passed=$((passed + 1)); }
fail() { echo "FAIL  $1"; failed=$((failed + 1)); }
detail() { sed 's/^/        /'; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
out=$work/out
err=$work/err

# run CMD...: run it with a time limit; sets st. Prints nothing.
run() {
  timeout $TIMEOUT "$@" > "$out" 2> "$err"
  st=$?
}

# ran_ok TOPIC WHAT: 0 if the last run exited 0, else a FAIL line saying why.
ran_ok() {
  case $st in
    0) return 0 ;;
    124) fail "$1: $2: did not stop within $TIMEOUT seconds (a loop that never ends? does readi return 0 at the end of the file?)" ;;
    3) fail "$1: $2: stopped with a sanitizer report:"; head -n 20 "$err" | detail ;;
    2) fail "$1: $2: exit status 2: $(head -n 1 "$err")" ;;
    1) fail "$1: $2: exit status 1: $(head -n 1 "$err")" ;;
    *) fail "$1: $2: exit status $st:"; head -n 20 "$err" | detail ;;
  esac
  return 1
}

# lines TOPIC WHAT EXPECTED [skip]: compare the output's lines (after the
# first skip lines) with EXPECTED's; the first difference is the FAIL line.
lines() {
  local topic=$1 what=$2 want=$3 skip=${4:-0} got n m k a b
  ran_ok "$topic" "$what" || return
  got=$work/got
  tail -n +$((skip + 1)) "$out" > "$got"
  if cmp -s "$got" "$want"; then
    pass "$topic: $what: $(n=$(wc -l < "$want"); [ $n -eq 1 ] && echo "1 line" || echo "$n lines"), the same as $(basename "$want")"
    return
  fi
  n=$(wc -l < "$got"); m=$(wc -l < "$want")
  for ((k = 1; k <= (n > m ? n : m); k++)); do
    a=$(sed -n "${k}p" "$got"); b=$(sed -n "${k}p" "$want")
    if [ $k -gt $n ]; then
      fail "$topic: $what: line $k: got no line, want \"$b\" (it printed $n lines, want $m)"
      return
    elif [ $k -gt $m ]; then
      fail "$topic: $what: line $k: got \"$a\", want no line (it printed $n lines, want $m)"
      return
    elif [ "$a" != "$b" ]; then
      fail "$topic: $what: line $k: got \"$a\", want \"$b\""
      return
    fi
  done
  fail "$topic: $what: the output differs from $(basename "$want") (a missing newline at the end?)"
}

# bytes TOPIC WHAT FILE: the output must be FILE's bytes exactly.
bytes() {
  local topic=$1 what=$2 want=$3 size wsize msg b
  ran_ok "$topic" "$what" || return
  wsize=$(wc -c < "$want")
  if cmp -s "$out" "$want"; then
    pass "$topic: $what: $wsize bytes, the same as $(basename "$want")"
    return
  fi
  size=$(wc -c < "$out")
  msg=$(LC_ALL=C cmp "$out" "$want" 2>&1)
  if [ "$size" -eq 0 ]; then
    fail "$topic: $what: printed nothing, want $wsize bytes"
  elif b=$(echo "$msg" | sed -n 's/.* differ: \(byte\|char\) \([0-9]*\),.*/\2/p') && [ -n "$b" ]; then
    # cmp counts bytes from 1; offsets in a file count from 0, as readi's off does.
    b=$((b - 1))
    fail "$topic: $what: differs from $(basename "$want") first at offset $b (file block $((b / BSIZE)), byte $((b % BSIZE)) of it)"
  elif [ "$size" -lt "$wsize" ]; then
    fail "$topic: $what: stopped after $size bytes, want $wsize (the bytes from offset $size on are missing)"
  else
    fail "$topic: $what: printed $size bytes, want $wsize: the first $wsize are right (does readi stop at ip->size?)"
  fi
}

# missing TOPIC PROG PATH: PROG must say PATH is not found: exit status 1,
# nothing on standard output.
missing() {
  local topic=$1 prog=$2 p=$3
  run ./$prog $IMG "$p"
  if [ $st -eq 1 ] && [ ! -s "$out" ]; then
    pass "$topic: $prog fs.bin $p: not found, as it should be"
  elif [ $st -eq 0 ]; then
    fail "$topic: $prog fs.bin $p: exit status 0, want 1 (not found): no such file in the image, but namei gave an inode"
    head -n 3 "$out" | detail
  else
    ran_ok "$topic" "$prog fs.bin $p" || true
  fi
}

BSIZE=1024
E=tests/expected

check_layout() {
  run ./xv6sb $IMG
  lines layout "xv6sb fs.bin (after the superblock line)" $E/layout.txt 1
}

check_ls() {
  run ./xv6ls $IMG /
  lines ls "xv6ls fs.bin /" $E/ls-root.txt
}

check_cat() {
  run ./xv6cat $IMG /README
  bytes cat "xv6cat fs.bin /README" tests/files/README
  run ./xv6cat $IMG /g
  bytes cat "xv6cat fs.bin /g" $E/cat-a-f.txt
}

check_indirect() {
  run ./xv6cat $IMG /usertests
  bytes indirect "xv6cat fs.bin /usertests" tests/files/usertests.bin
}

check_paths() {
  run ./xv6ls $IMG /a;                  lines paths "xv6ls fs.bin /a" $E/ls-a.txt
  run ./xv6ls $IMG /a/b;                lines paths "xv6ls fs.bin /a/b" $E/ls-a-b.txt
  run ./xv6ls $IMG //a/b/;              lines paths "xv6ls fs.bin //a/b/" $E/ls-a-b.txt
  run ./xv6ls $IMG /a/f;                lines paths "xv6ls fs.bin /a/f" $E/ls-a-f.txt
  run ./xv6ls $IMG /a/abcdefghijklmn;   lines paths "xv6ls fs.bin /a/abcdefghijklmn" $E/ls-long.txt
  run ./xv6ls $IMG /g;                  lines paths "xv6ls fs.bin /g" $E/ls-g.txt
  run ./xv6cat $IMG /a/f;               bytes paths "xv6cat fs.bin /a/f" $E/cat-a-f.txt
  run ./xv6cat $IMG /a/r;               bytes paths "xv6cat fs.bin /a/r" tests/files/README
  missing paths xv6ls /usertest
  missing paths xv6ls /a/c
  missing paths xv6cat /a/f/x
}

for p in xv6sb xv6ls xv6cat; do
  if [ ! -x ./$p ]; then echo "FAIL  build: ./$p is missing (make)"; exit 1; fi
done

[ $# -gt 0 ] || set -- layout ls cat indirect paths
for g in "$@"; do
  case $g in
    layout | ls | cat | indirect | paths) check_$g ;;
    *) echo "unknown test: $g (layout, ls, cat, indirect, paths)"; exit 2 ;;
  esac
done

echo "$passed passed, $failed failed."
[ $failed -eq 0 ]
