#!/bin/sh
# run.sh: the project's checkpoints and tools. The Makefile calls it:
#   make check-start   ->  sh check/run.sh start
#   make check-chain   ->  sh check/run.sh chain
#   make check-bytes   ->  sh check/run.sh bytes
#   make test          ->  sh check/run.sh all   (stops at the first that fails)
#   make run|gnu|gcc|cmp F=... S=... W=... IMG=...  ->  sh check/run.sh MODE F S W IMG
#   make               ->  sh check/run.sh status
#
# check-start   tests/start/NAME.s, a main written by hand: crt0.s and
#               NAME.s as one file (cat) through your s2as, then your
#               emulator with -n 1000000. The exit status and the console
#               output must be tests/start/expected.txt's and NAME.out's.
# check-chain   every program in labs/compiler's tests/STAGE/valid/ (all
#               seven stages): your s2cc, then crt0.s and NAME.s as one
#               file through your s2as, then your emulator. The exit
#               status and console output must be what gcc's build of the
#               same program did (labs/compiler's tests/expected.txt and
#               NAME.out). A program that calls sp_aligned gets the
#               course's tests/rt/check.s after its own code. The programs
#               with a NAME_client.c are left out: that file is C for gcc,
#               and joining it needs a linker.
# check-bytes   each image of the two checkpoints above, against the image
#               GNU as + ld (with your link.ld, relaxing as ld does by
#               default) + objcopy make from the same whole .s file. At
#               the first difference it prints the offset, both words and
#               the line of GNU's objdump -d there.
#
# Your tools run with ASAN_OPTIONS=exitcode=99 UBSAN_OPTIONS=exitcode=99,
# so a sanitizer report (status 99) is reported as a crash, never as a
# refusal, and under timeout 10 (the emulator under timeout 20).
# The emulator must print nothing on stderr: a fault or the step limit
# fails a test even when its exit status (1) happens to match.

CRT0=${CRT0:-crt0.s}
S2CC=${S2CC:-../compiler/s2cc}
S2AS=${S2AS:-../assembler/s2as}
EMU=${EMU:-../emu/emu}
CROSS=${CROSS:-riscv64-unknown-elf-}
CTESTS=${CTESTS:-$(dirname "$S2CC")/tests}
LDSCRIPT=link.ld
B=build
STEPS=1000000
DETAILS=3       # explain at most this many failures per checkpoint
STAGES="return unary binary locals if loops functions"
TEXT_BASE=65536   # 0x00010000
DATA_BASE=131072  # 0x00020000
export ASAN_OPTIONS=exitcode=99 UBSAN_OPTIONS=exitcode=99

RUN=""      # the emulator's time limit
TL=""       # s2cc's and s2as's
if command -v timeout > /dev/null 2>&1; then RUN="timeout 20"; TL="timeout 10"; fi

# ---------------------------------------------------------------- setup

need_crt0() {
    if [ ! -f "$CRT0" ]; then
        if [ "$CRT0" = crt0.s ]; then
            echo "FAIL  setup: there is no crt0.s: write it from your Part 17 start.s (README, step 1)"
        else
            echo "FAIL  setup: there is no $CRT0 (CRT0=$CRT0)"
        fi
        exit 1
    fi
}
need_tool() {   # NAME PATH HOW
    if [ ! -x "$2" ]; then
        echo "FAIL  setup: no $1 at $2: $3, or say where it is in config.mk"
        exit 1
    fi
}
need_s2as() { need_tool s2as "$S2AS" "build it (make s2as in labs/assembler)"; }
need_s2cc() { need_tool s2cc "$S2CC" "build it (make s2cc in labs/compiler)"; }
need_emu()  { need_tool emulator "$EMU" "build your Part 17 emulator (make emu in labs/emu)"; }
need_ctests() {
    if [ ! -f "$CTESTS/expected.txt" ]; then
        echo "FAIL  setup: no labs/compiler tests at $CTESTS (they are found next to your s2cc: $S2CC)"
        exit 1
    fi
}
need_link() {
    if [ ! -f "$LDSCRIPT" ]; then
        echo "FAIL  setup: there is no link.ld: copy your Part 17 one here (cp ../bare-metal/link.ld .)"
        exit 1
    fi
}
need_gnu() {
    for t in as ld objcopy objdump; do
        if ! command -v "${CROSS}$t" > /dev/null 2>&1; then
            echo "FAIL  setup: no ${CROSS}$t (the course's cross tools: setup's install.sh)"
            exit 1
        fi
    done
}

status() {
    missing=0
    say() { if [ "$1" = ok ]; then echo "  ok       $2"; else echo "  missing  $2"; missing=1; fi; }
    echo "What make test needs:"
    if [ -f "$CRT0" ]; then say ok "$CRT0"; else say no "$CRT0: write it from your Part 17 start.s (README, step 1)"; fi
    if [ -f "$LDSCRIPT" ]; then say ok link.ld; else say no "link.ld: cp ../bare-metal/link.ld ."; fi
    if [ -x "$S2CC" ]; then say ok "s2cc ($S2CC)"; else say no "s2cc at $S2CC: make s2cc in labs/compiler"; fi
    if [ -x "$S2AS" ]; then say ok "s2as ($S2AS)"; else say no "s2as at $S2AS: make s2as in labs/assembler"; fi
    if [ -x "$EMU" ]; then say ok "emulator ($EMU)"; else say no "emulator at $EMU: make emu in labs/emu"; fi
    if [ -f "$CTESTS/expected.txt" ]; then say ok "labs/compiler tests ($CTESTS)"; else say no "labs/compiler tests at $CTESTS"; fi
    if [ $missing -eq 0 ]; then echo "Next: make test"; else echo "(config.mk says where your tools are)"; fi
    exit 0
}

# ---------------------------------------------------------------- helpers

# why NAME ST ERRFILE: why a tool that should exit 0 did not.
why() {
    case $2 in
        99) echo "$1 crashed, or a sanitizer found a bug in it (exit status 99):"
            grep -m 8 -E 'ERROR|runtime error|SUMMARY|#[0-3] ' "$3" ;;
        124) echo "$1 did not finish within 10 seconds, so it was stopped." ;;
        *) if [ "$2" -gt 128 ]; then echo "$1 crashed? It was stopped by signal $(($2 - 128))."
           else echo "$1 exited with status $2:"; head -n 3 "$3"; fi ;;
    esac
}

# whole SRC OUT: OUT is crt0.s and SRC as one file (crt0.s first, so that
# _start is at 0x00010000), plus the course's check.s for a program that
# calls sp_aligned (check-chain only: EXTRA=yes).
whole() {
    if [ "${EXTRA:-}" = yes ] && grep -q sp_aligned "$1"; then
        cat "$CRT0" "$1" "$CTESTS/rt/check.s" > "$2"
    else
        cat "$CRT0" "$1" > "$2"
    fi
}

# s2as WHOLE OUT: your assembler; OUT.text.bin and OUT.data.bin. Returns
# 0, or 1 with the reason printed.
s2as() {
    rm -f "$2.text.bin" "$2.data.bin"
    $TL "$S2AS" "$1" "$2" < /dev/null > "$2.as.out" 2> "$2.as.err"
    rc=$?
    if [ $rc -ne 0 ]; then why s2as $rc "$2.as.err"; return 1; fi
    if [ ! -f "$2.text.bin" ] || [ ! -f "$2.data.bin" ]; then
        echo "s2as exited with status 0 but did not write $2.text.bin and $2.data.bin."
        return 1
    fi
    return 0
}

# s2cc SRC OUT.s: your compiler. Returns 0, or 1 with the reason printed.
s2cc() {
    rm -f "$2"
    $TL "$S2CC" "$1" -o "$2" < /dev/null > "$2.cc.out" 2> "$2.cc.err"
    rc=$?
    if [ $rc -ne 0 ]; then why s2cc $rc "$2.cc.err"; return 1; fi
    if [ ! -s "$2" ]; then echo "s2cc exited with status 0 but wrote no $2."; return 1; fi
    return 0
}

# gnu WHOLE OUT: GNU as + ld (link.ld) + objcopy: OUT.elf, OUT.text.bin,
# OUT.data.bin. Returns 0, or 1 with GNU's message printed.
gnu() {
    rm -f "$2.o" "$2.elf" "$2.text.bin" "$2.data.bin"
    if ! { "${CROSS}as" -march=rv32im -mabi=ilp32 "$1" -o "$2.o" &&
           "${CROSS}ld" -m elf32lriscv -T "$LDSCRIPT" "$2.o" -o "$2.elf" &&
           "${CROSS}objcopy" -O binary -j .text "$2.elf" "$2.text.bin" &&
           "${CROSS}objcopy" -O binary -j .rodata -j .data "$2.elf" "$2.data.bin"; } < /dev/null > "$2.gnu.log" 2>&1; then
        echo "GNU as or ld refused $1:"
        head -n 3 "$2.gnu.log"
        return 1
    fi
    return 0
}

# emu OUT: run OUT.text.bin and OUT.data.bin; status in est, the console
# in OUT.out, the emulator's messages in OUT.emu.err.
emu() {
    $RUN "$EMU" -n $STEPS "$1.text.bin" "$1.data.bin" < /dev/null > "$1.out" 2> "$1.emu.err"
    est=$?
}

# result OUT WANT CONSOLE HINT: compare a run with what it should do.
result() {
    if [ $est -eq 124 ] && [ -n "$RUN" ]; then
        echo "the program was still running after 20 seconds, so your emulator was stopped."
        return 1
    fi
    if [ -s "$1.emu.err" ]; then
        echo "the emulator stopped the program (exit status $est; it should exit with $2):"
        head -n 3 "$1.emu.err"
        [ -n "$4" ] && echo "$4"
        return 1
    fi
    if [ "$est" != "$2" ]; then
        echo "exit status $est, want $2."
        [ -n "$4" ] && echo "$4"
        return 1
    fi
    if [ -n "$3" ] && [ -f "$3" ]; then
        if ! cmp -s "$1.out" "$3"; then
            echo "the console output differs. Got:"
            head -c 200 "$1.out" | od -c | head -n 4
            echo "want:"
            od -c "$3" | head -n 4
            return 1
        fi
    elif [ -s "$1.out" ]; then
        echo "the program printed something; it should print nothing:"
        head -c 200 "$1.out" | od -c | head -n 4
        return 1
    fi
    return 0
}

word_at() { od -An -tx4 -j "$2" -N 4 "$1" 2> /dev/null | tr -d ' \n'; }
size_of() { wc -c < "$1" | tr -d ' '; }

# gnu_line ELF ADDR: the line of GNU's objdump -d for the word at ADDR.
gnu_line() {
    a=$(printf '%x' "$2")
    "${CROSS}objdump" -d "$1" | grep -m 1 "^ *$a:" | tr -s ' \t' ' ' | sed 's/^ //'
}

# differ MINE GNU ELF BASE WHAT: say where two images (WHAT: text or
# data) first differ. Returns 0 if they are the same, else 1 with the
# difference printed.
differ() {
    if cmp -s "$1" "$2"; then return 0; fi
    m=$(size_of "$1"); g=$(size_of "$2")
    short=$m; [ "$g" -lt "$short" ] && short=$g
    if [ "$m" != "$g" ] && cmp -s -n "$short" "$1" "$2"; then
        off=$short
    else
        off=$(cmp "$1" "$2" 2>&1 | sed -n 's/.* differ: byte \([0-9]*\).*/\1/p')
        off=$(( (off - 1) / 4 * 4 ))
    fi
    mw=$(word_at "$1" "$off"); [ -n "$mw" ] || mw="(none)"
    gw=$(word_at "$2" "$off"); [ -n "$gw" ] || gw="(none)"
    printf '%s: first difference at offset 0x%x (address 0x%08x): %s %s, GNU %s\n' \
        "$5" "$off" $(($4 + off)) "${MINE:-yours}" "$mw" "$gw"
    if [ "$4" -eq $TEXT_BASE ] && [ "$off" -lt "$g" ]; then
        echo "GNU's objdump -d there: $(gnu_line "$3" $(($4 + off)))"
    fi
    [ "$m" != "$g" ] && echo "(${MINE:-yours} is $m bytes, GNU's $g)"
    return 1
}

# ---------------------------------------------------------------- the tests

# The start tests: "NAME STATUS" lines.
start_list() { grep -v '^#' tests/start/expected.txt; }

# The labs/compiler programs check-chain runs: "STAGE NAME" lines. Those
# with a NAME_client.c go to $B/left-out.
chain_list() {
    mkdir -p "$B"
    : > "$B/left-out"
    for st in $STAGES; do
        for f in "$CTESTS/$st/valid/"*.c; do
            [ -f "$f" ] || continue
            n=$(basename "$f" .c)
            case $n in *_client) continue ;; esac
            if [ -f "$CTESTS/$st/valid/${n}_client.c" ]; then
                echo "$st/$n" >> "$B/left-out"
                continue
            fi
            echo "$st $n"
        done
    done
}

want() {   # KEY: labs/compiler's expected exit status for STAGE/valid/NAME
    awk -v k="$1" '!/^#/ && $1 == k { print $2; exit }' "$CTESTS/expected.txt"
}

START_HINT="(After main returns, crt0.s stores a0 to EXIT, 0xFFFF000C, with sw; putchar stores the byte in a0 to CONSOLE_OUT, 0xFFFF0000, and returns.)"

check_start_one() {   # NAME STATUS
    o=$B/start/$1
    whole "tests/start/$1.s" "$o.whole.s"
    s2as "$o.whole.s" "$o" || return 1
    emu "$o"
    cons=""; [ -f "tests/start/$1.out" ] && cons=tests/start/$1.out
    result "$o" "$2" "$cons" "$START_HINT"
}

check_chain_one() {   # STAGE NAME
    o=$B/chain/$1/$2
    s2cc "$CTESTS/$1/valid/$2.c" "$o.s" || return 1
    EXTRA=yes whole "$o.s" "$o.whole.s"
    s2as "$o.whole.s" "$o" || return 1
    emu "$o"
    w=$(want "$1/valid/$2")
    if [ -z "$w" ]; then echo "$CTESTS/expected.txt has no row for $1/valid/$2"; return 1; fi
    result "$o" "$w" "$CTESTS/$1/valid/$2.out" ""
}

# bytes_one SRC OUT KIND: KIND start (SRC is a hand-written main) or chain
# (SRC is a .c file).
bytes_one() {
    o=$2
    if [ "$3" = chain ]; then
        s2cc "$1" "$o.s" || return 1
        EXTRA=yes whole "$o.s" "$o.whole.s"
    else
        whole "$1" "$o.whole.s"
    fi
    s2as "$o.whole.s" "$o" || return 1
    gnu "$o.whole.s" "$o.gnu" || return 1
    differ "$o.text.bin" "$o.gnu.text.bin" "$o.gnu.elf" $TEXT_BASE text || return 1
    differ "$o.data.bin" "$o.gnu.data.bin" "$o.gnu.elf" $DATA_BASE data || return 1
    return 0
}

# One failure: for the first DETAILS, its name, why and how to try it
# (the group lines count the others).
failed() {   # LABEL TRY
    if [ $shown -lt $DETAILS ]; then
        echo "  FAIL  $1"
        sed 's/^/        /' "$B/why"
        echo "        try it: $2"
        shown=$((shown + 1))
    fi
}

check_start() {
    echo "check-start: your crt0.s with a main written by hand"
    need_crt0; need_s2as; need_emu
    mkdir -p "$B/start"
    pass=0 total=0 shown=0
    start_list > "$B/list"
    while read -r n w; do
        total=$((total + 1))
        if check_start_one "$n" "$w" > "$B/why" 2>&1; then
            pass=$((pass + 1))
            if [ -f "tests/start/$n.out" ]; then echo "  PASS  $n: exit $w, console \"$(cat "tests/start/$n.out")\""
            else echo "  PASS  $n: exit $w"; fi
        else
            failed "$n" "make run W=$B/start/$n.whole.s"
        fi
    done < "$B/list"
    summary start "$pass" "$total" "programs exit and print as they should"
}

check_chain() {
    echo "check-chain: the labs/compiler programs through s2cc, s2as and your emulator"
    need_crt0; need_s2cc; need_s2as; need_emu; need_ctests
    mkdir -p "$B"   # before the redirect below: the shell opens $B/list first
    pass=0 total=0 shown=0
    chain_list > "$B/list"
    last="" sp=0 sn=0
    while read -r st n; do
        if [ "$st" != "$last" ]; then
            [ -n "$last" ] && stage_line "$last" $sp $sn programs
            last=$st sp=0 sn=0
            mkdir -p "$B/chain/$st"
        fi
        total=$((total + 1)); sn=$((sn + 1))
        if check_chain_one "$st" "$n" > "$B/why" 2>&1; then
            pass=$((pass + 1)); sp=$((sp + 1))
        else
            failed "$st/$n" "make run F=$CTESTS/$st/valid/$n.c"
        fi
    done < "$B/list"
    [ -n "$last" ] && stage_line "$last" $sp $sn programs
    left
    summary chain "$pass" "$total" "programs run as gcc's builds of them do"
}

left() {
    if [ -s "$B/left-out" ]; then
        echo "  (left out: $(wc -l < "$B/left-out" | tr -d ' ') programs with a NAME_client.c, which needs gcc and a linker: $(tr '\n' ' ' < "$B/left-out" | sed 's/ $//'))"
    fi
}

check_bytes() {
    echo "check-bytes: your s2as against GNU as + ld (your link.ld) + objcopy"
    need_crt0; need_s2cc; need_s2as; need_ctests; need_link; need_gnu
    mkdir -p "$B/bytes/start"
    pass=0 total=0 shown=0
    start_list > "$B/list"
    while read -r n w; do
        total=$((total + 1))
        if bytes_one "tests/start/$n.s" "$B/bytes/start/$n" start > "$B/why" 2>&1; then pass=$((pass + 1))
        else failed "start/$n" "make cmp W=$B/bytes/start/$n.whole.s"; fi
    done < "$B/list"
    stage_line start $pass $total images
    chain_list > "$B/list"
    last="" sp=0 sn=0
    while read -r st n; do
        if [ "$st" != "$last" ]; then
            [ -n "$last" ] && stage_line "$last" $sp $sn images
            last=$st sp=0 sn=0
            mkdir -p "$B/bytes/$st"
        fi
        total=$((total + 1)); sn=$((sn + 1))
        if bytes_one "$CTESTS/$st/valid/$n.c" "$B/bytes/$st/$n" chain > "$B/why" 2>&1; then
            pass=$((pass + 1)); sp=$((sp + 1))
        else
            failed "$st/$n" "make cmp W=$B/bytes/$st/$n.whole.s"
        fi
    done < "$B/list"
    [ -n "$last" ] && stage_line "$last" $sp $sn images
    summary bytes "$pass" "$total" "images are the same as GNU's, byte for byte"
}

# stage_line GROUP PASS TOTAL WHAT: one line for a group of tests.
stage_line() {
    if [ "$2" -eq "$3" ]; then echo "  PASS  $1: all $3 $4"
    else echo "  FAIL  $1: $2 of $3 $4"; fi
}

summary() {   # CHECK PASS TOTAL WHAT
    if [ "$3" -eq 0 ]; then
        echo "FAIL  check-$1: no test programs were found, so nothing was checked."
        return 1
    fi
    if [ "$2" -eq "$3" ]; then
        echo "check-$1: all $3 $4."
        return 0
    fi
    echo "check-$1: $2 of $3 pass."
    [ $shown -lt $(($3 - $2)) ] && echo "(only the first $DETAILS failures are shown)"
    return 1
}

# ---------------------------------------------------------------- make run, gnu, gcc, cmp

say_run() { echo "$*"; "$@"; }

# pick MODE F S W: set src, kind (c, s or whole) and name; or exit.
pick() {
    n=0 src="" kind=""
    [ -n "$2" ] && { src=$2; kind=c; n=$((n + 1)); }
    [ -n "$3" ] && { src=$3; kind=s; n=$((n + 1)); }
    [ -n "$4" ] && { src=$4; kind=whole; n=$((n + 1)); }
    if [ $n -ne 1 ]; then
        echo "usage: make $1 F=prog.c, or make $1 S=prog.s (crt0.s goes first), or make $1 W=whole.s (a whole program)"
        exit 2
    fi
    if [ "$1" = gcc ] && [ "$kind" != c ]; then echo "usage: make gcc F=prog.c"; exit 2; fi
    if [ ! -f "$src" ]; then echo "there is no $src"; exit 2; fi
    name=$(basename "$src"); name=${name%.*}; name=${name%.whole}
}

# to_whole MODE: from F= or S=, make $out.whole.s (with s2cc or gcc for F=).
to_whole() {
    case $kind in
        c)  if [ "$1" = gcc ]; then
                # gcc's .s starts with directives that GNU as wants before
                # any instruction, so it is assembled on its own and linked
                # after crt0.s (GNU's tools have a linker).
                say_run "${CROSS}gcc" -march=rv32im -mabi=ilp32 -O0 -std=c17 -ffreestanding -S "$src" -o "$out.s" || exit 1
                return
            else
                need_s2cc
                echo "$S2CC $src -o $out.s"
                $TL "$S2CC" "$src" -o "$out.s" || { st=$?; [ $st -eq 99 ] && echo "(exit status 99: a crash, or a sanitizer report)"; exit 1; }
            fi
            echo "cat $CRT0 $out.s > $out.whole.s"; cat "$CRT0" "$out.s" > "$out.whole.s"
            wfile=$out.whole.s ;;
        s)  echo "cat $CRT0 $src > $out.whole.s"; cat "$CRT0" "$src" > "$out.whole.s"
            wfile=$out.whole.s ;;
        whole) wfile=$src ;;
    esac
}

tool_mode() {   # MODE F S W IMG
    mode=$1
    pick "$@"
    [ "$kind" = whole ] || need_crt0
    out=$B/$mode/$name
    mkdir -p "$B/$mode"
    rm -f "$out".*
    case $mode in
        run)
            need_s2as; need_emu
            to_whole run
            echo "$S2AS $wfile $out"
            $TL "$S2AS" "$wfile" "$out"; st=$?
            if [ $st -ne 0 ]; then [ $st -eq 99 ] && echo "(exit status 99: a crash, or a sanitizer report)"; exit 1; fi
            img=$out ;;
        gcc)
            need_emu; need_link; need_gnu
            to_whole gcc
            say_run "${CROSS}as" -march=rv32im -mabi=ilp32 "$CRT0" -o "$out.crt0.o" &&
            say_run "${CROSS}as" -march=rv32im -mabi=ilp32 "$out.s" -o "$out.o" &&
            say_run "${CROSS}ld" -m elf32lriscv -T "$LDSCRIPT" "$out.crt0.o" "$out.o" -o "$out.elf" &&
            say_run "${CROSS}objcopy" -O binary -j .text "$out.elf" "$out.text.bin" &&
            say_run "${CROSS}objcopy" -O binary -j .rodata -j .data "$out.elf" "$out.data.bin" || exit 1
            img=$out ;;
        gnu)
            need_emu; need_link; need_gnu
            to_whole gnu
            say_run "${CROSS}as" -march=rv32im -mabi=ilp32 "$wfile" -o "$out.o" &&
            say_run "${CROSS}ld" -m elf32lriscv -T "$LDSCRIPT" "$out.o" -o "$out.elf" &&
            say_run "${CROSS}objcopy" -O binary -j .text "$out.elf" "$out.text.bin" &&
            say_run "${CROSS}objcopy" -O binary -j .rodata -j .data "$out.elf" "$out.data.bin" || exit 1
            img=$out ;;
        cmp)
            need_link; need_gnu
            to_whole cmp
            if [ -n "$5" ]; then
                mine=$5
                [ -f "$mine" ] || { echo "there is no $mine"; exit 2; }
                data=""
            else
                need_s2as
                echo "$S2AS $wfile $out"
                $TL "$S2AS" "$wfile" "$out" || exit 1
                mine=$out.text.bin data=$out.data.bin
            fi
            gnu "$wfile" "$out.gnu" || exit 1
            echo "GNU: as, ld -T $LDSCRIPT, objcopy -> $out.gnu.text.bin"
            if [ -n "$5" ]; then MINE="the image"; fi
            if differ "$mine" "$out.gnu.text.bin" "$out.gnu.elf" $TEXT_BASE text; then
                echo "the text is the same: $(size_of "$mine") bytes"
            fi
            if [ -n "$data" ]; then
                if differ "$data" "$out.gnu.data.bin" "$out.gnu.elf" $DATA_BASE data; then
                    echo "the data is the same: $(size_of "$data") bytes"
                fi
            fi
            exit 0 ;;
    esac
    echo "$EMU -n $STEPS $img.text.bin $img.data.bin"
    "$EMU" -n $STEPS "$img.text.bin" "$img.data.bin" < /dev/null > "$img.out" 2> "$img.emu.err"
    rc=$?
    # The program's output, a newline if it did not end with one, then
    # the emulator's own messages (a fault or the step limit ends a run).
    cat "$img.out"
    if [ -s "$img.out" ] && [ "$(tail -c 1 "$img.out" | od -An -tx1 | tr -d ' ')" != 0a ]; then echo; fi
    cat "$img.emu.err"
    echo "exit status: $rc"
    exit 0
}

# ---------------------------------------------------------------- main

case ${1:-} in
    status) status ;;
    run | gnu | gcc | cmp) tool_mode "$@" ;;
esac

CHECKS="start chain bytes"
title() {
    case $1 in
        start) echo "your crt0.s (step 1)" ;;
        chain) echo "the whole chain (step 2)" ;;
        bytes) echo "the bytes against GNU's (step 3)" ;;
    esac
}
if [ "${1:-}" = all ]; then
    for c in $CHECKS; do
        if ! ( check_$c ); then
            echo
            echo "Fix check-$c first: $(title $c). The checkpoints after it did not run."
            exit 1
        fi
        echo
    done
    echo "All three checkpoints pass."
    exit 0
fi
case ${1:-} in
    start | chain | bytes) check_$1; exit $? ;;
    *) echo "usage: sh check/run.sh start | chain | bytes | all | status | run | gnu | gcc | cmp"; exit 2 ;;
esac
