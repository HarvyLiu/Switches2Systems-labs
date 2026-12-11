#!/bin/sh
# compare.sh: make compare (vm-project). One C program, four ways:
#   walker   ./s2walk -s FILE.c                        counts node visits
#   vm       ./s2vm -c FILE.c                          counts dispatches
#   s2cc     your s2cc's code on your emulator         counts RV32 steps (emu -c)
#   gcc      riscv64-unknown-elf-gcc -O0's code on     counts RV32 steps
#            your emulator
# The two RV32 legs link like Part 37's tests: your start.s and link.ld
# (in ../compiler), tests/rt/check.s and tests/rt/lib.c, Part 17's two
# objcopy lines; the emulator runs with -c -n 100000000.
#
#   make compare F=prog.c    one program: every leg must give the same exit
#                            status and console output; it prints the counts
#   make compare             every program in tests/bench, and also: each
#                            count is above 0, and s2cc's code runs at least
#                            as many RV32 instructions as gcc -O0's
#
# A count compares only with a count of the same kind: a node visit, a
# dispatch and an RV32 step are different amounts of work.
# Everything goes into build/compare/.

S2CC=${S2CC:-../compiler/s2cc}
EMU=${EMU:-../emu/emu}
COMPILER=${COMPILER:-../compiler}
CTESTS=${CTESTS:-$COMPILER/tests}
CROSS=${CROSS:-riscv64-unknown-elf-}
B=build/compare
STEPS=100000000
ARCH="-march=rv32im -mabi=ilp32"
export ASAN_OPTIONS=exitcode=99 UBSAN_OPTIONS=exitcode=99

setup() {
    mkdir -p "$B/rt" || exit 2
    if [ ! -x "$S2CC" ]; then
        echo "FAIL  setup: there is no s2cc at $S2CC: build your compiler (make in ../compiler), or say where it is: make compare S2CC=path"
        exit 1
    fi
    if [ ! -x "$EMU" ]; then
        echo "FAIL  setup: no emulator at $EMU: build it (make in ../emu), or say where it is: make compare EMU=path"
        exit 1
    fi
    for f in "$COMPILER/start.s" "$COMPILER/link.ld" "$CTESTS/rt/check.s" "$CTESTS/rt/lib.c"; do
        if [ ! -f "$f" ]; then
            echo "FAIL  setup: there is no $f (Part 37's folder has it once its make test passes)"
            exit 1
        fi
    done
    ${CROSS}gcc $ARCH -c "$COMPILER/start.s" -o "$B/rt/start.o" &&
    ${CROSS}gcc $ARCH -c "$CTESTS/rt/check.s" -o "$B/rt/check.o" &&
    ${CROSS}gcc $ARCH -O2 -std=c17 -ffreestanding -c "$CTESTS/rt/lib.c" -o "$B/rt/lib.o" || exit 2
}

# count WHAT FILE: N from the line "WHAT: N" in FILE (or nothing).
count() {
    sed -n "s/^$1: \([0-9][0-9]*\)\$/\1/p" "$2" | head -n 1
}

# others WHAT FILE: the lines of FILE that are not "WHAT: N".
others() {
    grep -v "^$1: [0-9][0-9]*\$" "$2"
}

# rv32 LEG ASM: link ASM, run it on the emulator with -c; sets status_LEG,
# writes $B/NAME.LEG.out and .err. Returns 1 if it could not run.
rv32() {
    leg=$1 asm=$2
    if ! ${CROSS}gcc $ARCH -nostdlib -T "$COMPILER/link.ld" "$B/rt/start.o" "$asm" "$B/rt/check.o" "$B/rt/lib.o" \
            -o "$B/$name.$leg.elf" 2> "$B/$name.$leg.ld"; then
        echo "  FAIL  $leg: GNU as or ld refused $asm:"
        grep -v '^collect2' "$B/$name.$leg.ld" | head -n 3 | sed 's/^/        /'
        return 1
    fi
    ${CROSS}objcopy -O binary -j .text "$B/$name.$leg.elf" "$B/$name.$leg.text.bin" &&
    ${CROSS}objcopy -O binary -j .rodata -j .data "$B/$name.$leg.elf" "$B/$name.$leg.data.bin" || return 1
    "$EMU" -c -n $STEPS "$B/$name.$leg.text.bin" "$B/$name.$leg.data.bin" < /dev/null > "$B/$name.$leg.out" 2> "$B/$name.$leg.err"
    st=$?
    if [ -z "$(count steps "$B/$name.$leg.err")" ]; then
        echo "  FAIL  $leg: your emulator printed no \"steps: N\" line on stderr with -c (exit status $st):"
        head -n 3 "$B/$name.$leg.err" | sed 's/^/        /'
        echo "        add -c to ../emu/main.c (README, \"make compare\")"
        return 1
    fi
    eval "status_$leg=$st"
    return 0
}

# one FILE: run the four legs; print the table. Returns 1 if they disagree.
one() {
    f=$1
    name=$(basename "$f" .c)
    echo "compare: $f"
    ./s2walk -s "$f" < /dev/null > "$B/$name.walk.out" 2> "$B/$name.walk.err"; status_walk=$?
    ./s2vm -c "$f" < /dev/null > "$B/$name.vm.out" 2> "$B/$name.vm.err"; status_vm=$?
    bad=0
    if ! "$S2CC" "$f" -o "$B/$name.s2cc.s" 2> "$B/$name.s2cc.cc"; then
        echo "  FAIL  s2cc: $S2CC refused $f:"
        head -n 3 "$B/$name.s2cc.cc" | sed 's/^/        /'
        return 1
    fi
    if ! ${CROSS}gcc $ARCH -O0 -std=c17 -ffreestanding -S "$f" -o "$B/$name.gcc.s" 2> "$B/$name.gcc.cc"; then
        echo "  FAIL  gcc: riscv64-unknown-elf-gcc refused $f:"
        head -n 3 "$B/$name.gcc.cc" | sed 's/^/        /'
        return 1
    fi
    rv32 s2cc "$B/$name.s2cc.s" || return 1
    rv32 gcc "$B/$name.gcc.s" || return 1

    visits=$(count visits "$B/$name.walk.err")
    dispatches=$(count dispatches "$B/$name.vm.err")
    steps_s2cc=$(count steps "$B/$name.s2cc.err")
    steps_gcc=$(count steps "$B/$name.gcc.err")
    ref=$B/$name.s2cc.out
    for leg in walk vm s2cc gcc; do
        case $leg in
            walk) label="walker"; what=visits; n=$visits; st=$status_walk ;;
            vm)   label="vm"; what=dispatches; n=$dispatches; st=$status_vm ;;
            s2cc) label="s2cc + emu"; what=steps; n=$steps_s2cc; st=$status_s2cc ;;
            gcc)  label="gcc + emu"; what=steps; n=$steps_gcc; st=$status_gcc ;;
        esac
        bytes=$(wc -c < "$B/$name.$leg.out" | tr -d ' ')
        note=""
        if [ "$st" != "$status_s2cc" ] || ! cmp -s "$B/$name.$leg.out" "$ref"; then
            note="  <- differs from s2cc + emu"
            bad=1
        fi
        if [ -n "$(others "$what" "$B/$name.$leg.err")" ]; then
            note="  <- printed on stderr: $(others "$what" "$B/$name.$leg.err" | head -n 1)"
            bad=1
        fi
        if [ -z "$n" ]; then
            n="?"
            note="  <- no \"$what: N\" line on stderr"
            bad=1
        fi
        printf '  %-10s  exit %3s  output %4s bytes  %-10s %10s%s\n' "$label" "$st" "$bytes" "$what" "$n" "$note"
    done
    if [ $bad -ne 0 ]; then
        echo "  FAIL  the four legs do not give the same exit status, output and nothing else on stderr"
        return 1
    fi
    for n in "$visits" "$dispatches" "$steps_s2cc" "$steps_gcc"; do
        if [ "$n" -eq 0 ]; then
            echo "  FAIL  a count is 0: each leg runs at least one step"
            return 1
        fi
    done
    ratio=$(awk -v a="$steps_s2cc" -v b="$steps_gcc" 'BEGIN { printf "%.2f", a / b }')
    echo "  every leg agrees; s2cc's code ran $ratio times as many RV32 instructions as gcc -O0's"
    return 0
}

if [ ! -x ./s2walk ] || [ ! -x ./s2vm ]; then
    echo "FAIL  setup: build ./s2walk and ./s2vm first (make)"
    exit 1
fi
setup
if [ $# -gt 0 ]; then
    if [ ! -f "$1" ]; then
        echo "compare: there is no $1"
        exit 2
    fi
    one "$1"
    exit $?
fi
total=0 good=0
for f in tests/bench/*.c; do
    total=$((total + 1))
    if one "$f"; then
        if [ "$steps_s2cc" -lt "$steps_gcc" ]; then
            echo "  FAIL  s2cc's code ran fewer RV32 instructions than gcc -O0's: is a step not counted?"
        else
            good=$((good + 1))
        fi
    fi
    echo
done
if [ $good -eq $total ]; then
    echo "compare: all $total programs agree."
    exit 0
fi
echo "compare: $good of $total programs agree."
exit 1
