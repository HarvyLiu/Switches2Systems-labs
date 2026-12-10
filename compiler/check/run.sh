#!/bin/sh
# run.sh: the compiler's checkpoints. The Makefile calls it:
#   make check-return     ->  sh check/run.sh return
#   make check-unary      ->  sh check/run.sh unary      (and so on)
#   make test             ->  sh check/run.sh all
#   make extra            ->  sh check/run.sh extra
#
# Each checkpoint compiles the programs in tests/STAGE/ with your ./s2cc:
#   valid/NAME.c        ./s2cc must exit 0 and write NAME.s. NAME.s is then
#                       assembled and linked by the course's cross-compiler
#                       (GNU as and ld) with your start.s and link.ld, the
#                       course's tests/rt/check.s and tests/rt/lib.c, and
#                       NAME_client.c if there is one (compiled by gcc -O0);
#                       objcopy makes the two image files, and your emulator
#                       runs them with -n 1000000. The exit status, and the
#                       console output (NAME.out, for programs that print),
#                       must be what gcc's own build of the same program did
#                       on the course's emulator (tests/expected.txt). The
#                       emulator must print nothing on stderr: a fault or a
#                       program still running at the step limit fails, even
#                       when the exit status (1) happens to match.
#                       From check-binary on, every "addi sp, sp, N" in
#                       NAME.s must have N a multiple of 16.
#   invalid/NAME.c      not C, or not C the way the chapters define it:
#                       ./s2cc must exit with status 1, print a message
#                       "FILE:LINE: error: ..." on stderr (with the line
#                       tests/expected.txt gives, where it gives one), and
#                       leave no NAME.s. These count only once ./s2cc
#                       compiles tests/return/valid/return_2.c, so that a
#                       compiler that refuses everything does not pass them.
#   unsupported/NAME.c  valid C that s2cc refuses on purpose: the same rules
#                       as invalid/.
#   extra/NAME.c        programs beyond the chapters (do ... while, ?:), run
#                       like valid/ only by make extra, never by make test.
#
# ./s2cc runs with ASAN_OPTIONS=exitcode=99 UBSAN_OPTIONS=exitcode=99, so a
# sanitizer report (status 99) is never taken for a refusal (status 1), and
# under timeout 10 (where timeout exists), so a loop in it that never moves
# on stops with a message instead of running forever.
# "all" runs the checkpoints in order and stops at the first one that fails.
# Everything goes into build/STAGE/.

S2CC=${S2CC:-./s2cc}
EMU=${EMU:-../emu/emu}
CROSS=${CROSS:-riscv64-unknown-elf-}
T=tests
B=build
STEPS=1000000   # about 65 times what the longest test needs
DETAILS=3       # explain at most this many failures per checkpoint
STAGES="return unary binary locals if loops functions"
ARCH="-march=rv32im -mabi=ilp32"
export ASAN_OPTIONS=exitcode=99 UBSAN_OPTIONS=exitcode=99

RUN=""      # the emulator's time limit
CC_RUN=""   # ./s2cc's
if command -v timeout > /dev/null 2>&1; then RUN="timeout 20"; CC_RUN="timeout 10"; fi
HUNG="did not finish within 10 seconds, so it was stopped: does a loop in it never move past a character?"

title() {
    case $1 in
        return)    echo "a compiler for one number (compiler-1)" ;;
        unary)     echo "unary operators (compiler-unary)" ;;
        binary)    echo "binary and relational operators (compiler-binary)" ;;
        locals)    echo "local variables (compiler-locals)" ;;
        if)        echo "if, blocks, && and || (compiler-if)" ;;
        loops)     echo "loops (compiler-loops)" ;;
        functions) echo "functions (compiler-functions)" ;;
        extra)     echo "extra programs, outside make test (do ... while, ?:)" ;;
        *)         return 1 ;;
    esac
}

# The chapter number of a stage: 1 for return ... 7 for functions.
stage_number() {
    i=1
    for s in $STAGES; do
        if [ "$s" = "$1" ]; then echo $i; return; fi
        i=$((i + 1))
    done
    echo 0
}

# want KEY: the row of tests/expected.txt for STAGE/GROUP/NAME, without the key.
want() {
    awk -v k="$1" '!/^#/ && $1 == k { $1 = ""; sub(/^ /, ""); print; exit }' "$T/expected.txt"
}

# report FILE: the start of a sanitizer's report, without the memory map
# that AddressSanitizer prints when it stops s2cc at 1 GB (util.c).
report() {
    grep -v -i -e 'process memory map' -e '^[[:space:]]*0x[0-9a-fA-F]*-0x' "$1" | head -n 12
}

# The runtime every test program is linked with, built once per run.
setup() {
    mkdir -p "$B/rt" || exit 2
    if [ ! -x "$S2CC" ]; then
        echo "FAIL  setup: there is no $S2CC: build it first (make)"
        exit 1
    fi
    if [ ! -x "$EMU" ]; then
        echo "FAIL  setup: no emulator at $EMU: build your Part 17 emulator (make in ../emu), or say where it is: make test EMU=path"
        exit 1
    fi
    if ! ${CROSS}gcc $ARCH -c start.s -o "$B/rt/start.o" 2> "$B/rt/start.err"; then
        echo "FAIL  setup: your start.s does not assemble:"
        head -n 5 "$B/rt/start.err"
        exit 1
    fi
    ${CROSS}gcc $ARCH -c "$T/rt/check.s" -o "$B/rt/check.o" &&
    ${CROSS}gcc $ARCH -O2 -std=c17 -ffreestanding -c "$T/rt/lib.c" -o "$B/rt/lib.o" || exit 2
    # A compiler that refuses every program would pass the invalid tests
    # for the wrong reason, so they count only once it compiles this one.
    rm -f "$B/rt/probe.s"
    # A program that hangs or crashes on it would do the same on every test.
    $CC_RUN "$S2CC" "$T/return/valid/return_2.c" -o "$B/rt/probe.s" > /dev/null 2> "$B/rt/probe.err"
    s=$?
    if [ $s -eq 124 ] && [ -n "$CC_RUN" ]; then
        echo "FAIL  setup: $S2CC $T/return/valid/return_2.c $HUNG"
        exit 1
    fi
    if [ $s -eq 99 ]; then
        echo "FAIL  setup: $S2CC crashed on $T/return/valid/return_2.c, or a sanitizer found a bug in it (exit status 99):"
        report "$B/rt/probe.err" | sed 's/^/        /'
        exit 1
    fi
    if [ $s -eq 0 ] && [ -s "$B/rt/probe.s" ]; then
        ACCEPTS=yes
    else
        ACCEPTS=no
    fi
}

# misaligned FILE: print the first "addi sp, sp, N" whose N is not a
# multiple of 16 (decimal or 0x hex), with its line number; nothing if none.
misaligned() {
    awk '
    function num(s,   neg, v, i, c) {
        neg = 0
        if (substr(s, 1, 1) == "-") { neg = 1; s = substr(s, 2) }
        else if (substr(s, 1, 1) == "+") s = substr(s, 2)
        v = 0
        if (tolower(substr(s, 1, 2)) == "0x") {
            s = tolower(substr(s, 3))
            for (i = 1; i <= length(s); i++) v = v * 16 + index("0123456789abcdef", substr(s, i, 1)) - 1
        } else v = s + 0
        return neg ? -v : v
    }
    {
        line = $0
        sub(/#.*/, "", line)
        if (match(line, /^[ \t]*addi[ \t]+sp[ \t]*,[ \t]*sp[ \t]*,[ \t]*[-+]?[0-9a-fA-FxX]+[ \t]*$/)) {
            n = line
            sub(/^.*,[ \t]*/, "", n)
            sub(/[ \t]*$/, "", n)
            if (num(n) % 16 != 0) { print NR ": " $0; exit }
        }
    }' "$1"
}

# check_valid STAGE GROUP NAME: say what is wrong and return 1, or return 0.
check_valid() {
    cst=$1 grp=$2 n=$3
    src=$T/$cst/$grp/$n.c
    w=$B/$cst
    rm -f "$w/$n.s" "$w/$n.elf" "$w/$n.text.bin" "$w/$n.data.bin"
    $CC_RUN "$S2CC" "$src" -o "$w/$n.s" > "$w/$n.cc.out" 2> "$w/$n.cc.err"
    s=$?
    if [ $s -eq 124 ] && [ -n "$CC_RUN" ]; then
        echo "s2cc $HUNG"
        return 1
    fi
    if [ $s -eq 99 ]; then
        echo "s2cc crashed, or a sanitizer found a bug in it (exit status 99):"
        report "$w/$n.cc.err"
        return 1
    fi
    if [ $s -ne 0 ]; then
        echo "s2cc refused a valid program (exit status $s):"
        head -n 3 "$w/$n.cc.err"
        return 1
    fi
    if [ ! -s "$w/$n.s" ]; then
        echo "s2cc exited with status 0 but wrote no $w/$n.s."
        return 1
    fi
    if [ "$(stage_number "$cst")" -ge 3 ] && [ -n "$(misaligned "$w/$n.s")" ]; then
        echo "sp must stay a multiple of 16 (the calling convention), but $w/$n.s moves it by a number that is not:"
        echo "  line $(misaligned "$w/$n.s")"
        return 1
    fi
    client=""
    if [ -f "$T/$cst/$grp/${n}_client.c" ]; then
        ${CROSS}gcc $ARCH -O0 -std=c17 -ffreestanding -c "$T/$cst/$grp/${n}_client.c" -o "$w/${n}_client.o" || return 1
        client="$w/${n}_client.o"
    fi
    if ! ${CROSS}gcc $ARCH -nostdlib -T link.ld "$B/rt/start.o" "$w/$n.s" $client \
            "$B/rt/check.o" "$B/rt/lib.o" -o "$w/$n.elf" 2> "$w/$n.ld.err"; then
        echo "GNU as or ld refused $w/$n.s:"
        grep -v '^collect2' "$w/$n.ld.err" | head -n 3
        return 1
    fi
    ${CROSS}objcopy -O binary -j .text "$w/$n.elf" "$w/$n.text.bin" &&
    ${CROSS}objcopy -O binary -j .rodata -j .data "$w/$n.elf" "$w/$n.data.bin" || return 1
    $RUN "$EMU" -n $STEPS "$w/$n.text.bin" "$w/$n.data.bin" > "$w/$n.out" 2> "$w/$n.emu.err"
    s=$?
    set -- $(want "$cst/$grp/$n")
    if [ $# -eq 0 ]; then
        echo "tests/expected.txt has no row for $cst/$grp/$n"
        return 1
    fi
    if [ $s -eq 124 ] && [ -n "$RUN" ]; then
        echo "the program was still running after 20 seconds, so your emulator was stopped."
        return 1
    fi
    if [ -s "$w/$n.emu.err" ]; then
        echo "the emulator stopped the program (exit status $s; it should exit with $1):"
        head -n 3 "$w/$n.emu.err"
        return 1
    fi
    if [ "$s" != "$1" ]; then
        echo "exit status $s, want $1 (gcc's build of the same program)."
        return 1
    fi
    if [ -f "$T/$cst/$grp/$n.out" ]; then
        if ! cmp -s "$w/$n.out" "$T/$cst/$grp/$n.out"; then
            echo "the console output differs from gcc's build. Got:"
            head -c 200 "$w/$n.out" | od -c | head -n 4
            echo "want:"
            od -c "$T/$cst/$grp/$n.out" | head -n 4
            return 1
        fi
    elif [ -s "$w/$n.out" ]; then
        echo "the program printed something; gcc's build prints nothing:"
        head -c 200 "$w/$n.out" | od -c | head -n 4
        return 1
    fi
    return 0
}

# check_invalid STAGE GROUP NAME: the same, for a program s2cc must refuse.
check_invalid() {
    cst=$1 grp=$2 n=$3
    src=$T/$cst/$grp/$n.c
    w=$B/$cst
    rm -f "$w/$n.s"
    if [ "$ACCEPTS" = no ]; then
        echo "first make ./s2cc compile tests/return/valid/return_2.c: a compiler that refuses every program would pass this for the wrong reason."
        return 1
    fi
    $CC_RUN "$S2CC" "$src" -o "$w/$n.s" > "$w/$n.cc.out" 2> "$w/$n.cc.err"
    s=$?
    if [ $s -eq 124 ] && [ -n "$CC_RUN" ]; then
        echo "s2cc $HUNG"
        return 1
    fi
    if [ $s -eq 0 ]; then
        if [ "$grp" = unsupported ]; then
            echo "s2cc accepted it (exit status 0). It is valid C, but outside the language of the chapters, so s2cc should refuse it."
        else
            echo "s2cc accepted a program it should refuse (exit status 0)."
        fi
        return 1
    fi
    if [ $s -eq 99 ]; then
        echo "s2cc crashed, or a sanitizer found a bug in it (exit status 99):"
        report "$w/$n.cc.err"
        return 1
    fi
    if [ $s -ne 1 ]; then
        echo "exit status $s, want 1:"
        head -n 3 "$w/$n.cc.err"
        return 1
    fi
    if [ ! -s "$w/$n.cc.err" ]; then
        echo "s2cc exited with status 1, but printed no message on stderr."
        return 1
    fi
    first=$(head -n 1 "$w/$n.cc.err")
    case $first in
        "$src:"[0-9]*": error: "*) ;;
        *)
            echo "the message should start \"$src:LINE: error: \", but it is:"
            echo "  $first"
            return 1 ;;
    esac
    got=${first#"$src:"}
    got=${got%%:*}
    set -- $(want "$cst/$grp/$n")
    if [ "$1" = line ] && [ "$2" != - ] && [ "$got" != "$2" ]; then
        echo "the error is on line $2, but the message says line $got:"
        echo "  $first"
        return 1
    fi
    if [ -e "$w/$n.s" ]; then
        echo "s2cc refused it, but left $w/$n.s behind."
        return 1
    fi
    return 0
}

checkpoint() {
    st=$1
    pass=0 total=0 shown=0
    echo "check-$st: $(title "$st")"
    if [ "$st" = extra ]; then
        list=$(cd "$T" && ls */extra/*.c 2> /dev/null | sed 's/\.c$//')
    else
        list=$(cd "$T" && ls "$st"/valid/*.c "$st"/invalid/*.c "$st"/unsupported/*.c 2> /dev/null | sed 's/\.c$//' | grep -v '_client$')
    fi
    for t in $list; do
        tst=${t%%/*}
        rest=${t#*/}
        grp=${rest%%/*}
        n=${rest#*/}
        mkdir -p "$B/$tst"
        total=$((total + 1))
        case $grp in
            valid|extra)
                check_valid "$tst" "$grp" "$n" > "$B/why" 2>&1
                ok=$?
                try="make run F=$T/$tst/$grp/$n.c" ;;
            *)
                check_invalid "$tst" "$grp" "$n" > "$B/why" 2>&1
                ok=$?
                try="$S2CC $T/$tst/$grp/$n.c -o $B/$tst/$n.s" ;;
        esac
        label=$grp/$n
        if [ "$st" = extra ]; then label=$tst/$grp/$n; fi
        if [ $ok -eq 0 ]; then
            pass=$((pass + 1))
            echo "  PASS  $label"
        else
            echo "  FAIL  $label"
            if [ $shown -lt $DETAILS ]; then
                sed 's/^/        /' "$B/why"
                echo "        try it: $try"
                shown=$((shown + 1))
            fi
        fi
    done
    if [ $pass -eq $total ]; then
        echo "check-$st: all $total tests pass."
        return 0
    fi
    echo "check-$st: $pass of $total tests pass."
    if [ $shown -lt $((total - pass)) ]; then echo "(the details are for the first $DETAILS failures only)"; fi
    return 1
}

if [ $# -eq 0 ]; then
    echo "usage: sh check/run.sh all | extra | STAGE... ($STAGES)"
    exit 2
fi
setup
if [ "$1" = all ]; then
    for st in $STAGES; do
        if ! checkpoint "$st"; then
            echo
            echo "Fix check-$st first ($(title "$st" | sed 's/.*(\(.*\))$/\1/')): the checkpoints after it build on it."
            exit 1
        fi
        echo
    done
    echo "All checkpoints pass."
    exit 0
fi
result=0
for st in "$@"; do
    if ! title "$st" > /dev/null; then
        echo "run.sh: no checkpoint called $st ($STAGES, or extra)"
        exit 2
    fi
    checkpoint "$st" || result=1
done
exit $result
