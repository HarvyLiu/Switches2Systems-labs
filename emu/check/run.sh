#!/bin/sh
# run.sh: the emulator's checkpoints. The Makefile calls it:
#   make check-decode   ->  sh check/run.sh decode
#   make check-alu      ->  sh check/run.sh alu         (and so on)
#   make test           ->  sh check/run.sh all
# Each checkpoint runs your ./emu on course test images from tests/ and
# compares what it prints and writes with the expected files there
# (made by the course's browser simulator). "all" runs the checkpoints in
# order and stops at the first one that fails.
# Part 19 adds csr, traps and timer, with their images in tests/traps. The
# Makefile sets TRAPS=yes once trap.c is in SRCS; then "all" runs them too,
# after exit.
# Part 21 adds user, pmp and kernel, with their images in tests/kernel, run
# with ./emu -u. The Makefile sets KERNEL=yes once user.c is in SRCS; then
# "all" runs them too, after timer.
# Part 35 adds elf, with its files in tests/elf, run as ./emu NAME.elf. The
# Makefile sets ELF=yes once elf.c is in SRCS; then "all" runs it last.

EMU=${EMU:-./emu}
COMPARE=${COMPARE:-check/compare}
T=tests
STEPS=2000000   # far more steps than any test image needs
DETAILS=3       # explain at most this many failures per checkpoint
CHECKPOINTS="decode alu control memory devices exit"
TRAP_CHECKPOINTS="csr traps timer"
KERNEL_CHECKPOINTS="user pmp kernel"
ELF_CHECKPOINTS="elf"

if [ ! -x "$EMU" ] || [ ! -x "$COMPARE" ]; then
    echo "run.sh: build first: make"
    exit 2
fi
RUN=""
if command -v timeout >/dev/null 2>&1; then RUN="timeout 60"; fi

tmp=$(mktemp -d) || exit 2
trap 'rm -rf "$tmp"' EXIT
trap 'exit 130' INT TERM

title() {
    case $1 in
        decode)  echo "the disassembler (emu-decode)" ;;
        alu)     echo "arithmetic, logic and shifts (emu-alu)" ;;
        control) echo "branches and jumps (emu-control)" ;;
        memory)  echo "loads, stores, multiply and divide (emu-memory)" ;;
        devices) echo "the console, the screen and faults (emu-devices-project)" ;;
        exit)    echo "the exit device (Part 17)" ;;
        csr)     echo "the CSR instructions (trap-project)" ;;
        traps)   echo "traps: exceptions, ecall, ebreak and mret (trap-project)" ;;
        timer)   echo "the timer, its interrupt, the counters and wfi (trap-project)" ;;
        user)    echo "U-mode: mret, ecall, the CSR check and the new CSRs (kernel-project)" ;;
        pmp)     echo "PMP: TOR, NA4 and NAPOT, locked entries and MPRV (kernel-project)" ;;
        kernel)  echo "the course kernel: system calls and tasks (kernel-project)" ;;
        elf)     echo "the ELF loader (loading, Part 35)" ;;
        *)       return 1 ;;
    esac
}

# Where a checkpoint's images are: tests/traps for Part 19's, tests/kernel
# for Part 21's, else tests.
dir_for() {
    case $1 in
        csr|traps|timer)  echo "$T/traps" ;;
        user|pmp|kernel)  echo "$T/kernel" ;;
        elf)              echo "$T/elf" ;;
        *)                echo "$T" ;;
    esac
}

# The flags a checkpoint runs ./emu with: -u (U-mode and PMP) for Part 21's.
flags_for() {
    case $1 in
        user|pmp|kernel)  echo "-u" ;;
        *)                echo "" ;;
    esac
}

# The images a checkpoint uses: all of them for decode (the two decode
# images first, smallest first), else the ones images.txt lists under that
# checkpoint.
images_for() {
    if [ "$1" != decode ]; then
        awk -v c="$1" '!/^#/ && $2 == c { print $1 }' "$(dir_for "$1")/images.txt"
    else
        awk '!/^#/ && NF && $1 == "decode-sum" { print $1 }' "$T/images.txt"
        awk '!/^#/ && NF && $1 == "decode-formats" { print $1 }' "$T/images.txt"
        awk '!/^#/ && NF && $1 !~ /^decode-(sum|formats)$/ { print $1 }' "$T/images.txt"
    fi
}

# Did your emulator crash, or did a sanitizer catch a bug in it?
crashed() {
    grep -q -e 'Sanitizer' -e 'runtime error:' "$1"
}

# check_dis NAME: say what is wrong and return 1, or return 0.
check_dis() {
    $RUN "$EMU" -d "$T/$1.text.bin" > "$tmp/got" 2> "$tmp/err"
    st=$?
    if crashed "$tmp/err"; then
        echo "your emulator crashed, or a sanitizer found a bug in it:"
        head -n 12 "$tmp/err"
        return 1
    fi
    if [ $st -ne 0 ]; then
        echo "./emu -d stopped with exit status $st:"
        head -n 5 "$tmp/err"
        return 1
    fi
    "$COMPARE" dis "$tmp/got" "$T/$1.dis"
}

# check_run NAME DIR [FLAGS]: run the image in DIR (with FLAGS), then compare
# how it stopped, the registers, the console and the screen.
check_run() {
    D=$2
    F=$3
    set -- $(grep "^$1 " "$D/images.txt")
    name=$1 stops=$3 code=$4 screen=$5
    # Part 35: an ELF file in tests/elf, else the two image files.
    if [ "$D" = "$T/elf" ]; then files="$D/$name.elf"; else files="$D/$name.text.bin $D/$name.data.bin"; fi
    rm -f "$tmp/screen.bin"
    if [ "$screen" = yes ]; then
        $RUN "$EMU" $F -n $STEPS $files "$tmp/screen.bin" > "$tmp/out" 2> "$tmp/err"
    else
        $RUN "$EMU" $F -n $STEPS $files > "$tmp/out" 2> "$tmp/err"
    fi
    st=$?
    if crashed "$tmp/err"; then
        echo "your emulator crashed, or a sanitizer found a bug in it:"
        head -n 12 "$tmp/err"
        return 1
    fi
    if [ $st -eq 124 ] && [ -n "$RUN" ]; then
        echo "your emulator was still running after 60 seconds, so it was stopped."
        return 1
    fi
    case $stops in
        done)
            if [ $st -ne 0 ]; then
                echo "the program should finish (exit status 0), but your emulator exited with status $st:"
                head -n 3 "$tmp/err"
                return 1
            fi ;;
        exited)
            want=$(( (code % 256 + 256) % 256 ))
            if [ $st -ne $want ]; then
                echo "the program stores $code to EXIT, so your emulator should exit with status $want, not $st."
                head -n 3 "$tmp/err"
                return 1
            fi ;;
        fault)
            if [ $st -eq 0 ]; then
                echo "the program should stop with a fault, but your emulator ran it to the end (exit status 0)."
                return 1
            fi
            if ! grep -qi fault "$tmp/err"; then
                echo "the program should stop with a fault (a message with the word \"fault\" on standard error), but your emulator exited with status $st:"
                head -n 3 "$tmp/err"
                return 1
            fi ;;
    esac
    # The same run with -r: the console output again, then the registers.
    # Skip the console part (it may not end with a newline).
    $RUN "$EMU" -r $F -n $STEPS $files > "$tmp/both" 2> /dev/null
    tail -c +$(( $(wc -c < "$tmp/out") + 1 )) "$tmp/both" > "$tmp/dump"
    if ! "$COMPARE" dump "$tmp/dump" "$D/$name.dump" > "$tmp/regs"; then
        echo "the registers at the end differ:"
        cat "$tmp/regs"
        return 1
    fi
    "$COMPARE" text "$tmp/out" "$D/$name.out" || return 1
    if [ "$screen" = yes ] && ! "$COMPARE" screen "$tmp/screen.bin" "$D/$name.screen.bin"; then
        echo "(the course's image viewer, in framebuffer mode, shows both files as pictures)"
        return 1
    fi
    return 0
}

# check_bad NAME: Part 35. The ELF file tests/elf/NAME.elf is broken: your
# emulator should refuse it (exit status 2, a message on standard error,
# nothing run), and still load a good one, so that a loader that refuses
# everything does not pass.
check_bad() {
    $RUN "$EMU" -n 10 "$T/elf/hello.elf" > /dev/null 2> "$tmp/err"
    if [ $? -eq 2 ] || crashed "$tmp/err"; then
        echo "first make ./emu load tests/elf/hello.elf: a loader that refuses every file would pass this for the wrong reason."
        return 1
    fi
    $RUN "$EMU" -n $STEPS "$T/elf/$1.elf" > "$tmp/out" 2> "$tmp/err"
    st=$?
    if crashed "$tmp/err"; then
        echo "your emulator crashed, or a sanitizer found a bug in it:"
        head -n 12 "$tmp/err"
        return 1
    fi
    if [ $st -ne 2 ] || [ ! -s "$tmp/err" ] || [ -s "$tmp/out" ]; then
        echo "this file is broken (see tests/elf/README.md), so your emulator should refuse it: say why on standard error, run nothing, and exit with status 2. It exited with status $st:"
        head -n 3 "$tmp/err"
        return 1
    fi
    return 0
}

checkpoint() {
    cp=$1 pass=0 total=0 shown=0
    dir=$(dir_for "$cp")
    flags=$(flags_for "$cp")
    echo "check-$cp: $(title "$cp")"
    if [ "$dir" = "$T/traps" ] && [ "$TRAPS" = no ]; then
        echo "  (trap.c is not in SRCS in the Makefile yet: add it first)"
    fi
    if [ "$dir" = "$T/kernel" ] && [ "$KERNEL" = no ]; then
        echo "  (user.c is not in SRCS in the Makefile yet: add it first, after trap.c)"
    fi
    if [ "$dir" = "$T/elf" ] && [ "$ELF" = no ]; then
        echo "  (elf.c is not in SRCS in the Makefile yet: add it first)"
    fi
    for n in $(images_for "$cp"); do
        total=$((total + 1))
        if [ "$cp" = decode ]; then
            check_dis "$n" > "$tmp/why" 2>&1
            ok=$?
            try="./emu -d tests/$n.text.bin"
        elif grep -q "^$n .* refused " "$dir/images.txt"; then
            check_bad "$n" > "$tmp/why" 2>&1
            ok=$?
            try="./emu $dir/$n.elf"
        else
            check_run "$n" "$dir" "$flags" > "$tmp/why" 2>&1
            ok=$?
            if [ "$dir" = "$T/elf" ]; then try="./emu -r $dir/$n.elf"; else try="./emu -r${flags:+ $flags} $dir/$n.text.bin $dir/$n.data.bin"; fi
            if grep -q "^$n .* yes$" "$dir/images.txt"; then try="$try $n.screen.bin"; fi
        fi
        if [ $ok -eq 0 ]; then
            pass=$((pass + 1))
            echo "  PASS  $n"
        else
            echo "  FAIL  $n"
            if [ $shown -lt $DETAILS ]; then
                sed 's/^/        /' "$tmp/why"
                echo "        try it: $try"
                shown=$((shown + 1))
            fi
        fi
    done
    if [ $pass -eq $total ]; then
        echo "check-$cp: all $total images pass."
        return 0
    fi
    echo "check-$cp: $pass of $total images pass."
    if [ $shown -lt $((total - pass)) ]; then echo "(the details are for the first $DETAILS failures only)"; fi
    return 1
}

if [ $# -eq 0 ]; then
    echo "usage: sh check/run.sh all | CHECKPOINT... ($CHECKPOINTS $TRAP_CHECKPOINTS $KERNEL_CHECKPOINTS $ELF_CHECKPOINTS)"
    exit 2
fi
if [ "$1" = all ]; then
    ALL=$CHECKPOINTS
    if [ "$TRAPS" = yes ]; then ALL="$CHECKPOINTS $TRAP_CHECKPOINTS"; fi
    if [ "$TRAPS" = yes ] && [ "$KERNEL" = yes ]; then ALL="$ALL $KERNEL_CHECKPOINTS"; fi
    if [ "$ELF" = yes ]; then ALL="$ALL $ELF_CHECKPOINTS"; fi
    for cp in $ALL; do
        if ! checkpoint "$cp"; then
            echo
            echo "Fix check-$cp first: the checkpoints after it build on it."
            exit 1
        fi
        echo
    done
    echo "All checkpoints pass."
    exit 0
fi
result=0
for cp in "$@"; do
    if ! title "$cp" > /dev/null; then
        echo "run.sh: no checkpoint called $cp ($CHECKPOINTS $TRAP_CHECKPOINTS $KERNEL_CHECKPOINTS $ELF_CHECKPOINTS)"
        exit 2
    fi
    checkpoint "$cp" || result=1
done
exit $result
