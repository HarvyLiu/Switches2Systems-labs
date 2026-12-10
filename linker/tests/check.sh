#!/usr/bin/env bash
# tests/check.sh: the tests of labs/linker. make runs them:
#   make test-elf       elf       A: minild -h, -S, -s against readelf
#   make test-resolve   resolve   B: link maps and link errors against ld
#   make test-fields    fields    C: the field writers on tests/fields.txt
#   make test-relocs    relocs    D: every word minild patches against ld's
#   make test-run       run       E: whole images against ld's, then the
#                                    programs on your emulator ($EMU)
#   make test           all five
# Directly: bash tests/check.sh elf resolve fields relocs run
#
# The programs are the .c and .s files in tests/ (copies of the chapter's
# main.c, lib.c and big.c among them, so your experiments in this folder
# do not change the tests) with this folder's start.s, built with the
# course's cross-compiler and -mno-relax into build/. GNU ld links each one
# with link.ld and --no-relax, and objcopy writes its two image files, as
# in Part 17; minild links the same objects. Each group stops at its first
# failure.

set -u
CROSS=${CROSS:-riscv64-unknown-elf-}
EMU=${EMU:-../emu/emu}
TIMEOUT=10
STEPS=1000000
# A sanitizer report exits 3, so it is not taken for a link error (1).
export ASAN_OPTIONS=exitcode=3 UBSAN_OPTIONS=exitcode=3:print_stacktrace=1
B=build
ARCH="-march=rv32im -mabi=ilp32"
CFLAGS="$ARCH -O2 -std=c17 -Wall -Wextra -ffreestanding -mno-relax"

# name:exit code:object files (without .o). Each program returns its exit
# code from main; start.s stores it to the exit device.
LINKS="prog:12:start main lib
carry:12:start big main lib
ptr:12:start main lib ptr
loop:10:start useloop loop lib
far:3:start usefar far farther
weak:99:start usel weakdef strongdef
weak2:10:start usel weakdef
weak3:99:start usel strongdef weakdef
weak4:10:start usel weakdef weakdef2"

passed=0
failed=0
pass() { echo "PASS  $1"; passed=$((passed + 1)); }
fail() { echo "FAIL  $1"; failed=$((failed + 1)); }
detail() { sed 's/^/        /'; }
norm() { sed -e 's/[[:space:]][[:space:]]*/ /g' -e 's/^ //' -e 's/ $//'; }
objs() { local o r=''; for o in $1; do r="$r $o.o"; done; echo "${r# }"; }

# Why minild stopped: a link error, a sanitizer report, a crash or a hang.
stopped() {  # STATUS ERRFILE
  case $1 in
    1) echo "minild failed: $(head -n 1 "$2")" ;;
    3) echo "minild stopped with a sanitizer report:" ;;
    124) echo "minild did not stop within $TIMEOUT seconds" ;;
    *) echo "minild stopped with exit status $1: $(head -n 1 "$2")" ;;
  esac
}

# The first line where two files differ, as 'line K: got "...", want "..."'.
first_diff() {  # GOT WANT
  awk 'FNR == NR { w[FNR] = $0; nw = FNR; next } { g[FNR] = $0; ng = FNR }
       END {
         n = nw > ng ? nw : ng
         for (i = 1; i <= n; i++) {
           if (i > ng) { printf "line %d: got nothing, want \"%s\"\n", i, w[i]; exit 1 }
           if (i > nw) { printf "line %d: got \"%s\", want no more lines\n", i, g[i]; exit 1 }
           if (g[i] != w[i]) { printf "line %d: got \"%s\", want \"%s\"\n", i, g[i], w[i]; exit 1 }
         }
       }' "$2" "$1"
}

# The objects, built only when a source is newer.
build_objects() {
  mkdir -p "$B"
  local src name flags
  for src in start.s tests/*.c tests/*.s; do
    name=$(basename "${src%.*}")
    [ "$B/$name.o" -nt "$src" ] && continue
    case $src in
      *.s) flags="$ARCH -mno-relax" ;;
      tests/common.c) flags="$CFLAGS -fcommon" ;;
      *) flags="$CFLAGS" ;;
    esac
    if ! ${CROSS}gcc $flags -c "$src" -o "$B/$name.o" > "$B/cc.log" 2>&1; then
      echo "could not compile $src:"
      cat "$B/cc.log"
      exit 2
    fi
  done
}

# GNU ld's link: build/NAME.elf and build/ld-NAME.text.bin, .data.bin
# (once per run of this script).
declare -A LINKED
ld_link() {  # NAME OBJECTS
  [ -n "${LINKED[$1]:-}" ] && return "${LINKED[$1]}"
  rm -f "$B/$1.elf" "$B/ld-$1.text.bin" "$B/ld-$1.data.bin"
  (cd "$B" && ${CROSS}gcc $ARCH -nostdlib -T ../link.ld -Wl,--no-relax $2 -o "$1.elf") > "$B/ld-$1.log" 2>&1 &&
    ${CROSS}objcopy -O binary -j .text "$B/$1.elf" "$B/ld-$1.text.bin" &&
    ${CROSS}objcopy -O binary -j .rodata -j .data "$B/$1.elf" "$B/ld-$1.data.bin"
  LINKED[$1]=$?
  return "${LINKED[$1]}"
}

# minild's link: build/my-NAME.text.bin, .data.bin, and the trace (-t).
my_link() {  # NAME OBJECTS
  rm -f "$B/my-$1.text.bin" "$B/my-$1.data.bin"
  (cd "$B" && timeout $TIMEOUT ../minild -o "my-$1" -t $2) > "$B/my-$1.trace" 2> "$B/my-$1.err"
}

# One instruction word, as objdump shows it at address ADDR.
dis() {  # WORD ADDR
  local w=$1
  printf "\\x${w:6:2}\\x${w:4:2}\\x${w:2:2}\\x${w:0:2}" > "$B/word.bin"
  ${CROSS}objdump -D -b binary -m riscv:rv32 --adjust-vma="0x$2" "$B/word.bin" 2>/dev/null |
    awk -F '\t' '/^ *[0-9a-f]+:/ { s = $3; if ($4 != "") s = s " " $4; print s }'
}

# ---------------------------------------------------------------- A: elf

# readelf's lines, cut down to the fields minild prints.
want_h() {
  ${CROSS}readelf -h "$1" | awk '
    function val(s) { sub(/^[^:]*:[ \t]*/, "", s); return s }
    function first(s) { split(val(s), a, " "); return a[1] }
    /^  Type:/ { print "Type: " first($0) }
    /^  Machine:/ { print "Machine: " val($0) }
    /^  Entry point address:/ { print "Entry point address: " val($0) }
    /^  Start of program headers:/ { print "Start of program headers: " first($0) }
    /^  Start of section headers:/ { print "Start of section headers: " first($0) }
    /^  Number of program headers:/ { print "Number of program headers: " val($0) }
    /^  Number of section headers:/ { print "Number of section headers: " val($0) }
    /^  Section header string table index:/ { print "Section header string table index: " val($0) }'
}
want_S() {
  ${CROSS}readelf -S -W "$1" | awk '
    /^  \[ *[0-9]+\]/ {
      i = substr($0, index($0, "[") + 1); i = substr(i, 1, index(i, "]") - 1) + 0
      rest = substr($0, index($0, "]") + 2)
      n = split(rest, f, " ")
      o = substr(rest, 1, 1) == " " ? 0 : 1       # section 0 has no name
      printf "[%2d] %s %s %s %s %s %s %s %s\n", i, (o ? f[1] : ""), f[1 + o], f[2 + o], f[3 + o], f[4 + o], f[n - 2], f[n - 1], f[n]
    }'
}
want_s() {
  ${CROSS}readelf -s -W "$1" | awk '
    /^Symbol table/ { print; next }
    /^ *[0-9]+:/ { print $1, $2, $3, $4, $5, $7, $8 }'
}
got_filter() {  # MODE
  case $1 in
    h) grep -v '^[[:space:]]*$' ;;
    S) grep -E '^[[:space:]]*\[[[:space:]]*[0-9]+\]' ;;
    s) grep -E '^([[:space:]]*[0-9]+:|Symbol table)' ;;
  esac
}

group_elf() {
  local files="main.o lib.o start.o far.o weakdef.o weakref.o common.o prog.elf"
  local m f st why n
  ld_link prog "$(objs "start main lib")" || { fail "elf: GNU ld could not link prog (see $B/ld-prog.log)"; return; }
  for m in h S s; do
    why=""
    n=0
    for f in $files; do
      timeout $TIMEOUT ./minild -$m "$B/$f" > "$B/got.txt" 2> "$B/err.txt"
      st=$?
      if [ $st -ne 0 ]; then
        why="minild -$m $f: $(stopped $st "$B/err.txt")"
        break
      fi
      got_filter $m < "$B/got.txt" | norm > "$B/got.norm"
      want_$m "$B/$f" | norm > "$B/want.norm"
      if ! why=$(first_diff "$B/got.norm" "$B/want.norm"); then
        why="minild -$m $f: $why"
        break
      fi
      why=""
      n=$((n + 1))
    done
    if [ -z "$why" ]; then
      pass "elf: minild -$m matches readelf -$m on $n files"
    else
      fail "elf: $why"
      if [ $st -eq 3 ]; then head -n 20 "$B/err.txt" | detail; fi
      echo "(compare ./minild -$m $B/$f with ${CROSS}readelf -$m -W $B/$f; spaces do not matter)" | detail
    fi
  done
}

# ---------------------------------------------------------------- B: resolve

group_resolve() {
  local line n o st why k=0
  # The link maps: every defined global symbol and its address.
  while IFS=: read -r n _ o; do
    ld_link "$n" "$(objs "$o")" || { fail "resolve: GNU ld could not link $n (see $B/ld-$n.log)"; return; }
    ${CROSS}nm -g --defined-only "$B/$n.elf" | awk '{ print $1, $3 }' | sort -k2 > "$B/want.map"
    (cd "$B" && timeout $TIMEOUT ../minild -m $(objs "$o")) > "$B/got.raw" 2> "$B/err.txt"
    st=$?
    if [ $st -ne 0 ]; then
      fail "resolve: $n ($(objs "$o")): $(stopped $st "$B/err.txt")"
      [ $st -eq 3 ] && head -n 20 "$B/err.txt" | detail
      return
    fi
    sort -k2 "$B/got.raw" > "$B/got.map"
    if ! why=$(first_diff "$B/got.map" "$B/want.map"); then
      fail "resolve: $n ($(objs "$o")): link map $why"
      echo "(./minild -m against ${CROSS}nm -g --defined-only, both sorted by name)" | detail
      return
    fi
    k=$((k + 1))
  done <<< "$LINKS
wref:0:start weakref"
  # The links that must fail: minild's message must be ld's (without ld's
  # (section+offset) parts), and minild must exit 1.
  for line in "dup:start dup1 dup2" "dupweak:start usel weakdef strongdef strong2" "undef:start main"; do
    n=${line%%:*}
    o=$(objs "${line#*:}")
    if (cd "$B" && ${CROSS}gcc $ARCH -nostdlib -T ../link.ld -Wl,--no-relax $o -o "$n.elf") > "$B/ld-$n.log" 2>&1; then
      fail "resolve: $n: GNU ld linked it, but it should fail"
      return
    fi
    awk -f tests/link-errors.awk "$B/ld-$n.log" | sort -u > "$B/want.err"
    (cd "$B" && timeout $TIMEOUT ../minild -m $o) > /dev/null 2> "$B/err.txt"
    st=$?
    awk -f tests/link-errors.awk "$B/err.txt" | sort -u > "$B/got.err"
    if [ $st -ne 1 ]; then
      if [ $st -eq 0 ]; then why="minild linked it (exit 0), but ld says"; else why="$(stopped $st "$B/err.txt"); ld says"; fi
      fail "resolve: $n ($o): $why: $(head -n 1 "$B/want.err")"
      [ $st -eq 3 ] && head -n 20 "$B/err.txt" | detail
      return
    fi
    if ! why=$(first_diff "$B/got.err" "$B/want.err"); then
      fail "resolve: $n ($o): error messages, $why"
      return
    fi
    k=$((k + 1))
  done
  pass "resolve: $k links: every map and error matches GNU ld's"
}

# ---------------------------------------------------------------- C: fields

group_fields() {
  local w name st
  timeout $TIMEOUT ./minild -F tests/fields.txt > "$B/fields.got" 2> "$B/err.txt"
  st=$?
  if [ $st -ne 0 ]; then
    fail "fields: $(stopped $st "$B/err.txt")"
    [ $st -eq 3 ] && head -n 20 "$B/err.txt" | detail
    return
  fi
  grep -E '^[uisbj] ' tests/fields.txt | sed 's/^[^#]*#[[:space:]]*//' > "$B/fields.notes"
  for w in u i s b j; do
    name=${w}_type
    if awk -v w="$w" -v name="$name" -v notes="$B/fields.notes" '
         { getline note < notes }
         $1 != w { next }
         { n++ }
         $5 != $4 && !bad { bad = 1
           printf "%s(0x%s, 0x%s) = 0x%s, want 0x%s: %s\n", name, $2, $3, $5, $4, note }
         END { if (!bad) printf "%d\n", n; exit bad }' "$B/fields.got" > "$B/fields.msg"; then
      pass "fields: $name gives the right word for all $(cat "$B/fields.msg") test words"
    else
      fail "fields: $(cat "$B/fields.msg")"
    fi
  done
}

# ---------------------------------------------------------------- D: relocs

# Compare the words at every address the trace names (P, and P + 4 for a
# call) in minild's images and ld's. Prints the first difference.
compare_sites() {  # NAME
  local n=$1
  od -An -v -tx4 -w4 "$B/ld-$n.text.bin" > "$B/lt.w"
  od -An -v -tx4 -w4 "$B/ld-$n.data.bin" > "$B/ld.w"
  od -An -v -tx4 -w4 "$B/my-$n.text.bin" > "$B/mt.w"
  od -An -v -tx4 -w4 "$B/my-$n.data.bin" > "$B/md.w"
  awk -v B="$B" '
    function hex(s,   i, v) { v = 0; s = tolower(s)
      for (i = 1; i <= length(s); i++) v = v * 16 + index("0123456789abcdef", substr(s, i, 1)) - 1
      return v }
    function load(f, arr,   w, k) { k = 0; while ((getline w < f) > 0) { gsub(/ /, "", w); arr[k++] = w } }
    function word(a, which) {
      if (a >= 131072) return which == "ld" ? LD[(a - 131072) / 4] : MD[(a - 131072) / 4]
      return which == "ld" ? LT[(a - 65536) / 4] : MT[(a - 65536) / 4] }
    BEGIN { load(B "/lt.w", LT); load(B "/ld.w", LD); load(B "/mt.w", MT); load(B "/md.w", MD) }
    { p = hex(substr($1, 3)); n = ($2 ~ /CALL/) ? 2 : 1; count++
      for (k = 0; k < n; k++) {
        a = p + 4 * k
        if (a % 4) { printf "%08x not word-aligned\t%s\n", a, $0; exit 1 }
        g = word(a, "my"); w = word(a, "ld")
        if (g != w) { printf "%08x %s %s\t%s\n", a, g, w, $0; exit 1 }
      } }
    END { print count + 0 }' "$B/my-$n.trace"
}

group_relocs() {
  local n o st r a g w line total=0 k=0
  while IFS=: read -r n _ o; do
    ld_link "$n" "$(objs "$o")" || { fail "relocs: GNU ld could not link $n (see $B/ld-$n.log)"; return; }
    my_link "$n" "$(objs "$o")"
    st=$?
    if [ $st -ne 0 ]; then
      fail "relocs: $n ($(objs "$o")): $(stopped $st "$B/my-$n.err")"
      [ $st -eq 3 ] && head -n 20 "$B/my-$n.err" | detail
      return
    fi
    if ! r=$(compare_sites "$n"); then
      read -r a g w <<< "${r%%$'\t'*}"
      line=${r#*$'\t'}
      if [ $((16#$a)) -ge $((0x20000)) ]; then
        fail "relocs: $n: the word at 0x$a: got $g, want $w"
      else
        fail "relocs: $n: the word at 0x$a: got $g ($(dis "$g" "$a")), want $w ($(dis "$w" "$a"))"
      fi
      echo "after: $line" | norm | detail
      return
    fi
    total=$((total + r))
    k=$((k + 1))
  done <<< "$LINKS"
  pass "relocs: $k links: all $total relocation entries patch the same words as GNU ld"
}

# ---------------------------------------------------------------- E: run

group_run() {
  local n x o st part out k=0
  while IFS=: read -r n x o; do
    ld_link "$n" "$(objs "$o")" || { fail "run: GNU ld could not link $n (see $B/ld-$n.log)"; return; }
    my_link "$n" "$(objs "$o")"
    st=$?
    if [ $st -ne 0 ]; then
      fail "run: $n ($(objs "$o")): $(stopped $st "$B/my-$n.err")"
      return
    fi
    for part in text data; do
      if ! out=$(cmp "$B/my-$n.$part.bin" "$B/ld-$n.$part.bin" 2>&1); then
        fail "run: $n: my-$n.$part.bin is not ld's: $(echo "$out" | sed "s|$B/||g")"
        return
      fi
    done
    k=$((k + 1))
  done <<< "$LINKS"
  pass "run: $k links: both image files are byte for byte the ones GNU ld and objcopy make"
  if [ ! -x "$EMU" ]; then
    fail "run: no emulator at $EMU: build it in labs/emu (make emu), or give make test EMU=path"
    return
  fi
  k=0
  while IFS=: read -r n x o; do
    timeout $TIMEOUT "$EMU" -n $STEPS "$B/my-$n.text.bin" "$B/my-$n.data.bin" > "$B/run-$n.out" 2>&1
    st=$?
    if [ $st -ne "$x" ]; then
      timeout $TIMEOUT "$EMU" -n $STEPS "$B/ld-$n.text.bin" "$B/ld-$n.data.bin" > /dev/null 2>&1
      if [ $? -eq $st ]; then
        fail "run: $n: exit status $st, want $x; ld's own images give $st too, so check your emulator ($EMU)"
      else
        fail "run: $n: exit status $st, want $x"
      fi
      head -n 5 "$B/run-$n.out" | detail
      return
    fi
    k=$((k + 1))
  done <<< "$LINKS"
  pass "run: $k programs linked by minild exit with the right code on $EMU"
}

# ---------------------------------------------------------------- main

if [ ! -x ./minild ]; then
  echo "FAIL  ./minild is missing (make)"
  exit 1
fi
build_objects
[ $# -gt 0 ] || set -- elf resolve fields relocs run
for g in "$@"; do
  case $g in
    elf | resolve | fields | relocs | run) group_$g ;;
    *) echo "unknown test: $g (elf, resolve, fields, relocs, run)"; exit 2 ;;
  esac
done

echo "$passed passed, $failed failed."
[ $failed -eq 0 ]
