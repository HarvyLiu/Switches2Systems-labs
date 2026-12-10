#!/usr/bin/env bash
# Switches -> Systems: check that esptool from install-esp.sh works with the
# course's RISC-V gcc. Prints OK or FAIL for each item, then a summary.
# Exit status is the number of FAILs.
#
#   bash check-esp.sh
set -u   # no pipefail: in "prog | grep" only grep decides the result

ESPTOOL_VERSION=4.7.0

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cd "$WORK"

PASS=0
FAILS=0

check() {
  local label="$1"; shift
  if "$@" >"$WORK/out.txt" 2>&1; then
    printf '  OK    %s\n' "$label"
    PASS=$((PASS + 1))
  else
    printf '  FAIL  %s\n' "$label"
    sed -n '1,3s/^/          | /p' "$WORK/out.txt"
    FAILS=$((FAILS + 1))
  fi
}

have() { command -v "$1" >/dev/null 2>&1; }

# A tiny ESP32-C3 program: it only loops. Its code goes where the ROM
# bootloader copies a RAM image (SRAM1 on the instruction bus, 0x40380000).
cat > tiny.s <<'EOF'
    .globl _start
_start:
    j _start
EOF

# Ubuntu's esptool 4.7.0 prints "esptool.py v4.7.0" and then "4.7.0".
version_ok() { [ "$(esptool version 2>/dev/null | tail -1)" = "$ESPTOOL_VERSION" ]; }
elf_ok()     { riscv64-unknown-elf-gcc -march=rv32imc_zicsr -mabi=ilp32 -nostdlib \
                 -Wl,-Ttext=0x40380000 -o tiny.elf tiny.s; }
image_ok()   { [ -e tiny.elf ] && esptool --chip esp32c3 elf2image -o tiny.bin tiny.elf \
                 && [ "$(head -c 1 tiny.bin | od -An -tx1 | tr -d ' ')" = "e9" ]; }
info_ok()    { [ -e tiny.bin ] && esptool --chip esp32c3 image_info tiny.bin | grep -q 'Entry point: 40380000'; }

echo "Switches -> Systems ESP32-C3 check"
echo
echo "Tools on your PATH:"
for t in esptool riscv64-unknown-elf-gcc; do
  check "$t" have "$t"
done
echo
echo "Tools that work:"
if have esptool; then
  check "esptool is version $ESPTOOL_VERSION ($(esptool version 2>/dev/null | tail -1))" version_ok
  if have riscv64-unknown-elf-gcc; then
    check "riscv64-unknown-elf-gcc builds a program for the ESP32-C3 (rv32imc)" elf_ok
    check "esptool --chip esp32c3 elf2image makes an image (it starts with 0xE9)" image_ok
    check "esptool --chip esp32c3 image_info reads the image back" info_ok
  fi
fi

echo
echo "Passed: $PASS   Failed: $FAILS"
if [ "$FAILS" -ne 0 ]; then
  echo "Something failed. Run install.sh, then install-esp.sh, then this check."
fi
exit "$FAILS"
