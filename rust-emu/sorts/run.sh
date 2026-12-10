#!/bin/sh
# run.sh: checkpoint 4, one machine and three languages. make sorts runs it:
#   sh sorts/run.sh EMU EMU_LAB
# It builds the sort in C (c/sort.c, with the Part 17 flags) and in Rust
# (rust/, cargo build --release), turns each into the two image files with
# the Part 17 objcopy lines, then runs them and the assembly sort (the C
# lab's tests/sort) on your emulator EMU. Each run must exit with status 0
# and leave the same screen as EMU_LAB/tests/sort.screen.bin. It prints the
# size of each image and how many instructions each one ran (emu -s).
# The files it makes are in sorts/out.

EMU=$1
LAB=$(cd "$2" 2>/dev/null && pwd)
cd "$(dirname "$0")" || exit 2
if [ ! -x "$EMU" ] || [ -z "$LAB" ] || [ ! -f "$LAB/tests/sort.screen.bin" ]; then
    echo "run.sh: build first (make), with the C lab next to this one"
    exit 2
fi
mkdir -p out
# A loop in your own emulator must not hang make: stop each run after 60 s,
# as the C checker does.
RUN=""
if command -v timeout >/dev/null 2>&1; then RUN="timeout 60"; fi

ARCH="-march=rv32im -mabi=ilp32"
echo "building the C sort and the Rust sort"
riscv64-unknown-elf-gcc $ARCH -O2 -g -std=c17 -Wall -Wextra -ffreestanding \
    -nostdlib -T link.ld start.s c/sort.c -lgcc -o out/sort-c.elf || exit 1
(cd rust && cargo build --release -q) || exit 1
cp rust/target/riscv32im-unknown-none-elf/release/sort out/sort-rust.elf
for n in sort-c sort-rust; do
    riscv64-unknown-elf-objcopy -O binary -j .text out/$n.elf out/$n.text.bin
    riscv64-unknown-elf-objcopy -O binary -j .rodata -j .data out/$n.elf out/$n.data.bin
done

result=0
printf "%-9s %6s %6s %13s  %s\n" sort text data instructions screen
for lang in assembly C Rust; do
    case $lang in
        assembly) img=$LAB/tests/sort ;;
        C)        img=out/sort-c ;;
        Rust)     img=out/sort-rust ;;
    esac
    rm -f out/screen.bin
    $RUN "$EMU" -s "$img.text.bin" "$img.data.bin" out/screen.bin > out/console 2> out/err
    st=$?
    steps=$(sed -n 's/^emu: \([0-9]*\) instructions ran$/\1/p' out/err)
    if [ $st -ne 0 ]; then
        screen="exit status $st, not 0"
        result=1
    elif cmp -s out/screen.bin "$LAB/tests/sort.screen.bin"; then
        screen="the same as tests/sort.screen.bin"
    else
        screen="DIFFERENT from tests/sort.screen.bin"
        result=1
    fi
    printf "%-9s %6d %6d %13s  %s\n" $lang $(wc -c < "$img.text.bin") $(wc -c < "$img.data.bin") "${steps:--}" "$screen"
    if [ $st -ne 0 ]; then sed 's/^/          /' out/console out/err | head -n 4; fi
done
if [ $result -eq 0 ]; then echo "make sorts: all three sorts pass."; else echo "make sorts: not all three sorts pass."; fi
exit $result
