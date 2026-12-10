#!/usr/bin/env bash
# tests/check.sh: the tests of the fsck project. make runs them:
#   make test-inodes   inodes  phases 1-3: superblock, log header, inodes
#   make test-dirs     dirs    phases 4-5: directories, link counts, orphans
#   make test-bitmap   bitmap  phase 6, then every whole output and exit status
#   make test-crash    crash   the two crash images, with and without -n
#   make test          all four
# Directly: bash tests/check.sh inodes dirs bitmap crash
#
# Each case makes a copy of images/fs.bin with ./fsdamage (the damages it
# names; "-" for none), in damaged/<case>.img, and runs ./fscheck on it.
# tests/expected/<case>.txt is the whole output the course's checker
# printed for that image. Checkpoints inodes and dirs compare only the
# lines of their own phases (by their formats in fscheck.h), so they pass
# before the later phases are written; bitmap and crash compare the whole
# output and the exit status.
#
# images/fs.bin is a real xv6 fs.img (the file-systems lab's image: mkfs,
# then one boot of xv6 under QEMU 8.2.2). The two crash states are
# byte-for-byte the disks that real crashes of xv6 left (see fsdamage.c).

set -u
TIMEOUT=10
IMG=images/fs.bin
E=tests/expected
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

# Which lines belong to which checkpoint (the formats in fscheck.h).
A='^(superblock: |log: |inode [0-9]+: (type is|size [0-9]+ (is larger|needs)|direct block|indirect )|block [0-9]+: used by inode [0-9]+ and again)'
B='^(root: |directory [0-9]+: |inode [0-9]+: (nlink is|[a-z ]+ with nlink -?[0-9]+ is not reachable)|orphan: )'
WHAT_inodes="superblock, log and inode lines"
WHAT_dirs="directory, link-count and orphan lines"
NONE_inodes="superblock, log or inode lines"
NONE_dirs="directory, link-count or orphan lines"

# what CASE DAMAGES: a description, from fsdamage -l.
what() {
  local c=$1 d=$2
  if [ "$d" = - ]; then echo "images/fs.bin, no damage"; return; fi
  case $d in
    *" "*) echo "${d// / + }" ;;
    *) ./fsdamage -l | awk -v n="$d" '$1 == n { $1 = ""; sub(/^ +/, ""); print }' ;;
  esac
}

# make_image CASE DAMAGES: sets img (the image to check). 1 if fsdamage failed.
make_image() {
  local c=$1 d=$2
  if [ "$d" = - ]; then img=$IMG; return 0; fi
  img=damaged/$c.img
  # shellcheck disable=SC2086
  if ! ./fsdamage $IMG "$img" $d 2> "$err"; then
    fail "$topic: $c: ./fsdamage could not make it: $(head -n 1 "$err")"
    return 1
  fi
}

# run_check CASE [-n]: runs ./fscheck on img; sets st. 1 (and a FAIL line)
# if it did not finish normally (exit 0, 1 or 2).
run_check() {
  local c=$1; shift
  timeout $TIMEOUT ./fscheck "$@" "$img" > "$out" 2> "$err"
  st=$?
  case $st in
    0 | 1) return 0 ;;
    2) [ ! -s "$err" ] && return 0 # "cannot check further" (stdout)
       fail "$topic: $c: ./fscheck ${*:+$* }$img: exit status 2: $(head -n 1 "$err")" ;;
    124) fail "$topic: $c: ./fscheck ${*:+$* }$img: did not stop within $TIMEOUT seconds (a directory walk that never ends?)" ;;
    3) fail "$topic: $c: ./fscheck ${*:+$* }$img: stopped with a sanitizer report:"; head -n 20 "$err" | detail ;;
    *) fail "$topic: $c: ./fscheck ${*:+$* }$img: exit status $st:"; head -n 20 "$err" | detail ;;
  esac
  return 1
}

# first_diff GOT WANT: the first differing line, as text for a FAIL line.
first_diff() {
  local got=$1 want=$2 n m k a b
  n=$(wc -l < "$got"); m=$(wc -l < "$want")
  for ((k = 1; k <= (n > m ? n : m); k++)); do
    a=$(sed -n "${k}p" "$got"); b=$(sed -n "${k}p" "$want")
    if [ $k -gt $n ]; then echo "got no line, want \"$b\""; return
    elif [ $k -gt $m ]; then echo "got \"$a\", want no more lines"; return
    elif [ "$a" != "$b" ]; then echo "line $k: got \"$a\", want \"$b\""; return
    fi
  done
  echo "the output differs from the expected one (a missing newline at the end?)"
}

# phase_case CASE DAMAGES: compare only this checkpoint's lines.
phase_case() {
  local c=$1 d=$2 re what none desc
  if [ "$topic" = inodes ]; then re=$A; what=$WHAT_inodes; none=$NONE_inodes
  else re=$B; what=$WHAT_dirs; none=$NONE_dirs; fi
  desc=$(what "$c" "$d")
  make_image "$c" "$d" || return
  run_check "$c" || return
  grep -E "$re" "$out" > "$work/got"
  sed "s|damaged/$c.img|$img|" "$E/$c.txt" | grep -E "$re" > "$work/want"
  local m; m=$(wc -l < "$work/want")
  if cmp -s "$work/got" "$work/want"; then
    if [ "$m" -eq 0 ]; then pass "$topic: $c ($desc): no $none, as expected"
    else pass "$topic: $c ($desc): its $what are right ($m)"; fi
  else
    fail "$topic: $c ($desc): $(first_diff "$work/got" "$work/want") (comparing only the $what)"
  fi
}

# whole_case CASE DAMAGES WANT_STATUS [-n]: the whole output and the exit status.
whole_case() {
  local c=$1 d=$2 want_st=$3 opt=${4:-} desc exp
  desc=$(what "$c" "$d")
  make_image "$c" "$d" || return
  run_check "$c" $opt || return
  exp=$E/$c${opt:+-n}.txt
  sed "s|damaged/$c.img|$img|" "$exp" > "$work/want"
  if ! cmp -s "$out" "$work/want"; then
    fail "$topic: $c ($desc): ./fscheck ${opt:+$opt }$img: $(first_diff "$out" "$work/want")"
  elif [ $st -ne "$want_st" ]; then
    fail "$topic: $c ($desc): ./fscheck ${opt:+$opt }$img: the output is right, but the exit status is $st, want $want_st"
  else
    local n; n=$(wc -l < "$out")
    [ "$n" -eq 1 ] && n="its 1 line" || n="all $n lines"
    pass "$topic: $c ($desc): ./fscheck ${opt:+$opt }$img: $n and exit status $st right"
  fi
}

# The cases: CASE DAMAGES (quoted when there are several).
INODE_CASES=(
  "clean -"
  "sb_ninodes sb_ninodes"
  "bad_type bad_type"
  "direct_out direct_out"
  "direct_meta direct_meta"
  "indirect_out indirect_out"
  "indirect_entry_out indirect_entry_out"
  "double_use double_use"
  "size_hole size_hole"
  "size_tail size_tail"
  "log_garbage log_garbage"
  "three_inodes bad_type direct_out indirect_entry_out"
)
DIR_CASES=(
  "clean -"
  "bad_dot bad_dot"
  "root_dotdot root_dotdot"
  "nlink_high nlink_high"
  "lost_file lost_file"
  "entry_to_free entry_to_free"
  "orphan orphan"
  "dir_twice dir_twice"
  "four_dirs lost_file entry_to_free nlink_high orphan"
)
# CASE STATUS DAMAGES
WHOLE_CASES=(
  "clean 0 -"
  "sb_ninodes 2 sb_ninodes"
  "bad_type 1 bad_type"
  "direct_out 1 direct_out"
  "direct_meta 1 direct_meta"
  "indirect_out 1 indirect_out"
  "indirect_entry_out 1 indirect_entry_out"
  "bitmap_clear 1 bitmap_clear"
  "bitmap_leak 1 bitmap_leak"
  "double_use 1 double_use"
  "bad_dot 1 bad_dot"
  "root_dotdot 1 root_dotdot"
  "nlink_high 1 nlink_high"
  "lost_file 1 lost_file"
  "entry_to_free 1 entry_to_free"
  "orphan 0 orphan"
  "dir_twice 1 dir_twice"
  "size_hole 1 size_hole"
  "size_tail 1 size_tail"
  "log_garbage 1 log_garbage"
  "three_inodes 1 bad_type direct_out indirect_entry_out"
  "four_dirs 1 lost_file entry_to_free nlink_high orphan"
  "two_bitmap 1 bitmap_clear bitmap_leak"
)

check_inodes() { local x; for x in "${INODE_CASES[@]}"; do phase_case ${x%% *} "${x#* }"; done; }
check_dirs() { local x; for x in "${DIR_CASES[@]}"; do phase_case ${x%% *} "${x#* }"; done; }
check_bitmap() {
  local x c rest
  for x in "${WHOLE_CASES[@]}"; do
    c=${x%% *}; rest=${x#* }
    whole_case "$c" "${rest#* }" "${rest%% *}"
  done
}
check_crash() {
  whole_case crash_after_commit crash_after_commit 0
  whole_case crash_after_commit crash_after_commit 0 -n
  whole_case crash_mid_install crash_mid_install 0
  whole_case crash_mid_install crash_mid_install 1 -n
}

for p in fscheck fsdamage; do
  if [ ! -x ./$p ]; then echo "FAIL  build: ./$p is missing (make)"; exit 1; fi
done
mkdir -p damaged

[ $# -gt 0 ] || set -- inodes dirs bitmap crash
for topic in "$@"; do
  case $topic in
    inodes | dirs | bitmap | crash) check_$topic ;;
    *) echo "unknown test: $topic (inodes, dirs, bitmap, crash)"; exit 2 ;;
  esac
done

echo "$passed passed, $failed failed."
[ $failed -eq 0 ]
