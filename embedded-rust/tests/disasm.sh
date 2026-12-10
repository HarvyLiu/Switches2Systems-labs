#!/usr/bin/env bash
# tests/disasm.sh ELF FUNCTION...: disassemble functions of a Rust program
# for the ESP32-C3, with the course's binutils (make dump runs it).
#
#   bash tests/disasm.sh target/riscv32imc-unknown-none-elf/release/three-ways three_ways::hal_on
#
# objdump -d on the ELF that rustc makes prints every compressed (C)
# instruction as ".insn" (binutils 2.42), so this script copies .text out as
# raw bytes and disassembles those bytes as riscv:rv32 instead, at the
# addresses .text has in the ELF. FUNCTION is a name as nm -C prints it.
set -euo pipefail
CROSS=${CROSS:-riscv64-unknown-elf-}
if [ "$#" -lt 2 ]; then echo "usage: bash tests/disasm.sh ELF FUNCTION..." >&2; exit 2; fi
elf=$1; shift
text=$("${CROSS}readelf" -S -W "$elf" | awk '{ for (i = 1; i <= NF; i++) if ($i == ".text") { print $(i + 2); exit } }')
raw=$(mktemp)
trap 'rm -f "$raw"' EXIT
"${CROSS}objcopy" -O binary --only-section=.text "$elf" "$raw"
for f in "$@"; do
  line=$("${CROSS}nm" -C -S "$elf" | awk -v f="$f" '$4 == f && NF == 4 { print $1, $2; exit }')
  if [ -z "$line" ]; then echo "== $f: not in $elf"; continue; fi
  addr=${line% *}; size=${line#* }
  echo "== $f at 0x$addr, $((16#$size)) bytes"
  "${CROSS}objdump" -D -b binary -m riscv:rv32 --adjust-vma="0x$text" \
    --start-address="0x$addr" --stop-address="$(printf '0x%x' $((16#$addr + 16#$size)))" "$raw" \
    | grep -E '^ *[0-9a-f]+:'
done
