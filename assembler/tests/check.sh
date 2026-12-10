#!/usr/bin/env bash
# tests/check.sh: the tests of labs/assembler. make runs them:
#   make test-tokens    tokens    checkpoint 0 (36.1): s2as -t against tests/tokens/*.tok
#   make test-symbols   symbols   checkpoint 1 (36.1): s2as -s against tests/progs/*.sym,
#                                 and the label errors
#   make test-encode    encode    checkpoint 2 (36.2): build/test_encode on tests/encode/cases.txt
#   make test-bytes     bytes     checkpoint 3 (36.2): every program against tests/progs/*.bin
#   make test-errors    errors    checkpoint 4 (36.2): tests/errs/*.s must be refused
#   make test-run       run       checkpoint 5 (36.2): the course programs on $EMU
#   make test           all six, in order, stopping at the first checkpoint that fails
#   make test-gnu       gnu       (optional) your images against GNU as + ld
#   make diff P=NAME    diff      your NAME image against the course's, with $EMU -d
#
# Every expected file was made by the course's own assembler (the one in
# the course's browser pages) and checked against GNU as + ld. Each
# checkpoint stops at its first failure. s2as runs with ASan and UBSan; a
# sanitizer report makes it exit 99, which is reported as a crash, never as
# "s2as refused the program".

set -u
EMU=${EMU:-../emu/emu}
CROSS=${CROSS:-riscv64-unknown-elf-}
LDSCRIPT=${LDSCRIPT:-../bare-metal/link.ld}
export ASAN_OPTIONS=exitcode=99 UBSAN_OPTIONS=exitcode=99:print_stacktrace=1
TIMEOUT=10
STEPS=2000000
B=build
mkdir -p "$B"

passed=0
failed=0
pass() { echo "PASS  $1"; passed=$((passed + 1)); }
fail() { echo "FAIL  $1"; failed=$((failed + 1)); }
detail() { sed 's/^/        /'; }

# The test programs, in the order test-bytes takes them: base instructions
# first, then pseudo-instructions, then data, then reach.s.
BYTES="decode-sum alu shifts branches loadstore decode-formats mul div
fault-console-read fault-exit-byte fault-fetch fault-illegal fault-misaligned
fault-outside fault-text-write pseudo li2 calls recursion loop console exit
screen sort tricky tricky-crlf reach"
# test-symbols: the sort first, then the rest.
SYMBOLS="sort tricky tricky-crlf li2 pseudo reach alu branches calls console
decode-formats decode-sum div exit fault-console-read fault-exit-byte
fault-fetch fault-illegal fault-misaligned fault-outside fault-text-write
loadstore loop mul recursion screen shifts"
# The broken programs whose error 36.1's code finds: a label defined twice,
# a label never defined.
LABEL_ERRORS="dup e5-twice undef e4-undefined"

# tricky.s with CR LF line endings (as a file saved on Windows): every LF
# becomes CR LF; the last line still has no newline.
crlf() {
  sed '$!s/$/\r/' tests/progs/tricky.s > "$B/tricky-crlf.s"
  local lf crlf lines
  lf=$(wc -c < tests/progs/tricky.s); crlf=$(wc -c < "$B/tricky-crlf.s"); lines=$(wc -l < tests/progs/tricky.s)
  if [ "$crlf" -ne $((lf + lines)) ]; then
    echo "FAIL  could not make $B/tricky-crlf.s ($crlf bytes, want $((lf + lines)))"; exit 2
  fi
}
src() {  # NAME: its source file
  if [ "$1" = tricky-crlf ]; then echo "$B/tricky-crlf.s"; else echo "tests/progs/$1.s"; fi
}

# Run ./s2as ARGS... with a time limit: stdout in $B/out, stderr in $B/err, status in $st.
s2as() {
  timeout $TIMEOUT ./s2as "$@" > "$B/out" 2> "$B/err"
  st=$?
}
# Why s2as stopped with status $st when we wanted W: "exited 3 (want 0): TODO: ...".
why() {  # W
  case $st in
    99) echo "crashed? It stopped with a sanitizer report (exit 99):" ;;
    124) echo "did not stop within $TIMEOUT seconds" ;;
    *) if [ "$st" -gt 128 ]; then echo "crashed? It was stopped by signal $((st - 128))"
       else echo "exited $st (want $1)$( [ -s "$B/err" ] && echo ": $(head -n 1 "$B/err")")"; fi ;;
  esac
}
report() { [ "$st" = 99 ] && grep -m 8 -E 'ERROR|runtime error|SUMMARY|#[0-3] ' "$B/err" | detail; }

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

# The line numbers of the error messages in $B/err for file F, one per
# line; "?" for a line that is not "F:LINE: error: ...".
error_lines() {  # F
  awk -v f="$1" '{ p = f ":"; if (index($0, p) == 1) { r = substr($0, length(p) + 1); if (match(r, /^[0-9]+: error: /)) { print substr(r, 1, index(r, ":") - 1); next } } print "?" }' "$B/err"
}

# ---------------------------------------------------------------- 36.1

group_tokens() {
  local n f k=0
  for n in lines bad sort tricky tricky-crlf; do
    case $n in
      lines | bad) f=tests/tokens/$n.s ;;
      *) f=$(src "$n") ;;
    esac
    local want=tests/tokens/${n%-crlf}.tok wanterr=tests/tokens/${n%-crlf}.err
    s2as -t "$f"
    local wst=0; [ -s "$wanterr" ] && wst=1
    if [ "$st" -ne "$wst" ]; then
      fail "tokens: ./s2as -t $f $(why $wst)"; report; return
    fi
    if ! d=$(first_diff "$B/out" "$want"); then
      fail "tokens: ./s2as -t $f: $d"; return
    fi
    error_lines "$f" > "$B/errlines"
    if ! d=$(first_diff "$B/errlines" "$wanterr"); then
      fail "tokens: ./s2as -t $f: the error lines on stderr (the line numbers, one per error): $d"
      head -n 5 "$B/err" | detail; return
    fi
    k=$((k + 1))
  done
  pass "tokens: s2as -t splits $k files as the course's tokenizer does (lines.s, bad.s, sort.s, tricky.s, tricky.s with CR LF)"
}

group_symbols() {
  local n f line k=0
  for n in $SYMBOLS; do
    f=$(src "$n")
    s2as -s "$f"
    if [ "$st" -ne 0 ]; then fail "symbols: ./s2as -s $f $(why 0)"; report; return; fi
    if ! d=$(first_diff "$B/out" "tests/progs/${n%-crlf}.sym"); then
      fail "symbols: ./s2as -s $f: $d"; return
    fi
    k=$((k + 1))
  done
  pass "symbols: $k programs give the course's symbol table"
  for n in $LABEL_ERRORS; do
    f=tests/errs/$n.s
    line=$(awk -v n="$n" '$1 == n { print $2 }' tests/errs/lines.txt)
    s2as -s "$f"
    if [ "$st" -ne 1 ]; then fail "symbols: ./s2as -s $f $(why 1), an error on line $line"; report; return; fi
    if [ "$(error_lines "$f" | head -n 1)" != "$line" ]; then
      fail "symbols: ./s2as -s $f: the first message must start \"$f:$line: error:\""
      head -n 3 "$B/err" | detail; return
    fi
    if [ -s "$B/out" ]; then fail "symbols: ./s2as -s $f printed a symbol table; after an error it prints none"; return; fi
    pass "symbols: $f: refused, line $line"
  done
}

# ---------------------------------------------------------------- 36.2

group_encode() {
  timeout $TIMEOUT "$B/test_encode" tests/encode/cases.txt > "$B/out" 2> "$B/err"
  st=$?
  case $st in
    0) cat "$B/out"; passed=$((passed + 1)) ;;
    1) cat "$B/out"; failed=$((failed + 1)) ;;
    3) fail "encode: $(head -n 1 "$B/err")" ;;
    99) fail "encode: crashed? A sanitizer report (exit 99):"; grep -m 8 -E 'ERROR|runtime error|SUMMARY|#[0-3] ' "$B/err" | detail ;;
    *) fail "encode: build/test_encode stopped with status $st"; head -n 5 "$B/err" | detail ;;
  esac
}

# The first differing word of two images, for a message.
word_at() { od -An -tx4 -j "$2" -N 4 "$1" 2>/dev/null | tr -d ' \n'; }
first_word_diff() {  # GOT WANT BASE
  local c off
  c=$(cmp "$1" "$2" 2>&1)
  case $c in
    *"EOF on $1"*) echo "yours is shorter: $(wc -c < "$1") bytes, want $(wc -c < "$2")"; return ;;
    *"EOF on $2"*) echo "yours is longer: $(wc -c < "$1") bytes, want $(wc -c < "$2")"; return ;;
  esac
  off=$(echo "$c" | sed -n 's/.*byte \([0-9]*\).*/\1/p')
  off=$(( (off - 1) / 4 * 4 ))
  printf 'the word at 0x%08x (byte %d): got 0x%s, want 0x%s\n' $(( $3 + off )) "$off" "$(word_at "$1" "$off")" "$(word_at "$2" "$off")"
}

group_bytes() {
  local n f k=0
  for n in $BYTES; do
    f=$(src "$n")
    rm -f "$B/$n.text.bin" "$B/$n.data.bin"
    s2as "$f" "$B/$n"
    if [ "$st" -ne 0 ]; then fail "bytes: ./s2as $f $B/$n $(why 0)"; report; return; fi
    local sec
    for sec in text data; do
      if [ ! -f "$B/$n.$sec.bin" ]; then
        fail "bytes: ./s2as $f $B/$n exited 0 but wrote no $B/$n.$sec.bin"; return
      fi
    done
    local p=${n%-crlf}
    if ! cmp -s "$B/$n.text.bin" "tests/progs/$p.text.bin"; then
      fail "bytes: $n.text.bin: $(first_word_diff "$B/$n.text.bin" "tests/progs/$p.text.bin" 65536)"
      echo "        (make diff P=$p shows both listings)"; return
    fi
    if ! cmp -s "$B/$n.data.bin" "tests/progs/$p.data.bin"; then
      fail "bytes: $n.data.bin: $(first_word_diff "$B/$n.data.bin" "tests/progs/$p.data.bin" 131072)"; return
    fi
    pass "bytes: $n ($(wc -c < "$B/$n.text.bin") + $(wc -c < "$B/$n.data.bin") bytes)"
    k=$((k + 1))
  done
}

group_errors() {
  local f n line
  for f in tests/errs/*.s; do
    n=$(basename "$f" .s)
    line=$(awk -v n="$n" '$1 == n { print $2 }' tests/errs/lines.txt)
    rm -f "$B/$n.text.bin" "$B/$n.data.bin"
    s2as "$f" "$B/$n"
    if [ "$st" -ne 1 ]; then fail "errors: ./s2as $f $(why 1), an error on line $line"; report; return; fi
    if [ "$(error_lines "$f" | head -n 1)" != "$line" ]; then
      fail "errors: ./s2as $f: the first message must start \"$f:$line: error:\""
      head -n 3 "$B/err" | detail; return
    fi
    if [ -e "$B/$n.text.bin" ] || [ -e "$B/$n.data.bin" ]; then
      fail "errors: ./s2as $f wrote an image file; after an error it writes none"; return
    fi
    pass "errors: $n: refused, line $line: $(head -n 1 "$B/err" | cut -c 1-90)"
  done
}

group_run() {
  if [ ! -x "$EMU" ]; then
    fail "run: no emulator at $EMU: build yours in labs/emu (make emu), or give make test EMU=path"
    return
  fi
  local n code screen f sarg ost
  while read -r n code screen; do
    case $n in \#* | "") continue ;; esac
    f=tests/progs/$n.s
    s2as "$f" "$B/$n"
    if [ "$st" -ne 0 ]; then fail "run: ./s2as $f $B/$n $(why 0)"; report; return; fi
    sarg=""; [ "$screen" = yes ] && sarg=$B/$n.screen.bin
    rm -f "$B/$n.screen.bin"
    timeout 20 "$EMU" -n $STEPS "$B/$n.text.bin" "$B/$n.data.bin" $sarg > "$B/$n.out" 2> "$B/$n.err"
    ost=$?
    if [ "$code" = fault ]; then
      if [ $ost -ne 1 ] || [ ! -s "$B/$n.err" ]; then
        fail "run: $n: exit status $ost, want 1 and a fault message on stderr (the program faults on purpose)"
        head -n 3 "$B/$n.err" | detail; return
      fi
    else
      if [ $ost -ne "$code" ] || [ -s "$B/$n.err" ]; then
        fail "run: $n: exit status $ost, want $code and nothing on stderr"
        head -n 3 "$B/$n.err" | detail; return
      fi
    fi
    if ! cmp -s "$B/$n.out" "tests/run/$n.out"; then
      fail "run: $n: the console output differs from tests/run/$n.out"
      head -n 3 "$B/$n.out" | detail; return
    fi
    if [ "$screen" = yes ] && ! cmp -s "$B/$n.screen.bin" "tests/run/$n.screen.bin"; then
      fail "run: $n: the screen differs from tests/run/$n.screen.bin"; return
    fi
    pass "run: $n: exit $ost$( [ "$code" = fault ] && echo ' (a fault, on purpose)'), console $(wc -c < "$B/$n.out") bytes$( [ "$screen" = yes ] && echo ', screen same')"
  done < tests/run/images.txt
}

# ---------------------------------------------------------------- not in make test

group_gnu() {
  if [ ! -f "$LDSCRIPT" ]; then
    fail "gnu: no linker script at $LDSCRIPT: give make test-gnu LDSCRIPT=path/to/your/Part17/link.ld"; return
  fi
  local list f n
  if [ -n "${1:-}" ]; then list=$1; else list=$(for n in $BYTES; do src "$n"; done); fi
  for f in $list; do
    n=$(basename "$f" .s)
    s2as "$f" "$B/$n"
    if [ "$st" -ne 0 ]; then fail "gnu: ./s2as $f $(why 0)"; report; continue; fi
    if ! { "${CROSS}as" -march=rv32im -mabi=ilp32 "$f" -o "$B/$n.o" &&
           "${CROSS}ld" -m elf32lriscv -T "$LDSCRIPT" -e 0x10000 "$B/$n.o" -o "$B/$n.elf" &&
           "${CROSS}objcopy" -O binary -j .text "$B/$n.elf" "$B/$n.gnu.text.bin" &&
           "${CROSS}objcopy" -O binary -j .rodata -j .data "$B/$n.elf" "$B/$n.gnu.data.bin"; } > "$B/gnu.log" 2>&1; then
      fail "gnu: $f: GNU as or ld refused it:"; head -n 3 "$B/gnu.log" | detail; continue
    fi
    if cmp -s "$B/$n.text.bin" "$B/$n.gnu.text.bin" && cmp -s "$B/$n.data.bin" "$B/$n.gnu.data.bin"; then
      pass "gnu: $n: the same bytes as GNU as + ld"
    else
      fail "gnu: $n: $(cmp "$B/$n.text.bin" "$B/$n.gnu.text.bin" 2>&1 | head -n 1) $(cmp "$B/$n.data.bin" "$B/$n.gnu.data.bin" 2>&1 | head -n 1)"
    fi
  done
}

group_diff() {
  local n=${1:-}
  if [ -z "$n" ] || [ ! -f "tests/progs/$n.s" ]; then echo "usage: make diff P=NAME, with NAME one of tests/progs/*.s (such as P=sort)"; exit 2; fi
  if [ ! -x "$EMU" ]; then echo "no emulator at $EMU: give make diff EMU=path P=$n"; exit 2; fi
  s2as "tests/progs/$n.s" "$B/$n"
  if [ "$st" -ne 0 ]; then echo "./s2as tests/progs/$n.s $(why 0)"; report; exit 1; fi
  "$EMU" -d "$B/$n.text.bin" > "$B/$n.mine.dis" 2>&1
  "$EMU" -d "tests/progs/$n.text.bin" > "$B/$n.want.dis" 2>&1
  echo "< yours ($B/$n.text.bin)   > the course's (tests/progs/$n.text.bin)"
  if diff "$B/$n.mine.dis" "$B/$n.want.dis"; then echo "(the text is the same)"; fi
  cmp "$B/$n.data.bin" "tests/progs/$n.data.bin" && echo "(the data is the same)"
  exit 0
}

# ---------------------------------------------------------------- main

# The expected files must still be the course's: tests/SUMS has the
# sha256 of every file in tests/progs, tokens, errs and run. A file that
# changed (say, an image written over by ./s2as PROG.s OUT) stops here.
check_sums() {
  local sum bad
  if command -v sha256sum > /dev/null 2>&1; then sum=sha256sum
  elif command -v shasum > /dev/null 2>&1; then sum="shasum -a 256"
  else return 0; fi
  if [ ! -f tests/SUMS ]; then
    echo "FAIL  tests/SUMS is missing: get it back from the course's copy of the lab"; exit 1
  fi
  $sum $(awk '{ print $2 }' tests/SUMS) > "$B/sums" 2> /dev/null
  bad=$(awk 'FILENAME == ARGV[1] { got[$2] = $1; next } got[$2] != $1 { print $2; exit }' "$B/sums" tests/SUMS)
  if [ -n "$bad" ]; then
    echo "FAIL  $bad is not the course's file any more (changed or removed): get it back from the course's copy of the lab, then test again"
    exit 1
  fi
}

if [ ! -x ./s2as ] && [ "${1:-}" != encode ]; then
  echo "FAIL  ./s2as is missing (make)"
  exit 1
fi
[ $# -gt 0 ] || set -- tokens symbols encode bytes errors run
check_sums
crlf
chapter() { case $1 in tokens | symbols) echo 36.1 ;; *) echo 36.2 ;; esac; }
groups=$#
for g in "$@"; do
  case $g in
    tokens | symbols | encode | bytes | errors | run)
      before=$failed
      group_$g
      if [ $failed -gt $before ] && [ $groups -gt 1 ]; then
        echo "make test stopped at test-$g ($(chapter "$g")): the checkpoints after it did not run."
        exit 1
      fi ;;
    gnu) shift; group_gnu "$@"; break ;;
    diff) shift; group_diff "$@" ;;
    *) echo "unknown test: $g (tokens, symbols, encode, bytes, errors, run, gnu, diff)"; exit 2 ;;
  esac
done

echo "$passed passed, $failed failed."
[ $failed -eq 0 ]
