#!/usr/bin/env bash
# Switches -> Systems: check that the tools from install-xv6.sh work with the
# course's RISC-V gcc, then build xv6 and boot it to its shell prompt.
# Prints OK, FAIL or SKIP for each item, then a summary.
# Exit status is the number of FAILs.
#
#   bash check-xv6.sh
#
# The boot uses a copy of the plain xv6 lab (xv6-run, next to setup/), so
# your own lab folders are never touched. XV6_TREE=<folder> picks another
# xv6 tree. Building and booting takes a minute or two.
set -u   # no pipefail: in "prog | grep" only grep decides the result

QEMU_MIN=7.2   # what MIT 6.1810's tools page asks for

HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="$(mktemp -d)"
QEMU_PID=""
cleanup() {
  if [ -n "$QEMU_PID" ]; then kill -KILL -- "-$QEMU_PID" 2>/dev/null; wait "$QEMU_PID" 2>/dev/null; fi
  rm -rf "$WORK"
}
trap cleanup EXIT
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

cat > tiny.c <<'EOF'
long add(long a, long b) { return a + b; }
EOF

# "QEMU emulator version 8.2.2 (Debian 1:8.2.2+ds-0ubuntu1.18)" -> 8.2.2
qemu_version() { qemu-system-riscv64 --version 2>/dev/null | head -1 | sed -nE 's/^QEMU emulator version ([0-9]+(\.[0-9]+)+).*/\1/p'; }
qemu_ok()      { local v; v="$(qemu_version)"; [ -n "$v" ] && [ "$(printf '%s\n' "$QEMU_MIN" "$v" | sort -V | head -1)" = "$QEMU_MIN" ]; }
gdb_ok()       { gdb-multiarch -q -nx -batch -ex 'set architecture riscv:rv64' | grep -q 'riscv:rv64'; }
bc_ok()        { [ "$(echo '8.2 >= 7.2' | bc)" = 1 ]; }
python_ok()    { python3 -c 'import pty, select, subprocess, signal; print("ok")' | grep -qx ok; }
rv64_ok()      { riscv64-unknown-elf-gcc -march=rv64gc -mabi=lp64d -mcmodel=medany -ffreestanding -nostdlib -O -c tiny.c -o tiny.o \
                   && riscv64-unknown-elf-objdump -f tiny.o | grep -q 'elf64-littleriscv'; }
# install-xv6.sh's labs folder: the one above setup/, else ~/labs.
if [ "$(basename "$HERE")" = setup ]; then LABS="$(dirname "$HERE")"; else LABS="$HOME/labs"; fi
# ~/.gdbinit trusts LABS: an add-auto-load-safe-path line names it or a
# folder above it (a folder covers every file below it).
gdbinit_ok()   {
  local p
  while read -r p; do
    p="${p%/}"
    if [ "$LABS" = "$p" ] || case "$LABS" in "$p"/*) true ;; *) false ;; esac; then return 0; fi
  done < <(sed -n 's/^add-auto-load-safe-path  *//p' "$HOME/.gdbinit" 2>/dev/null)
  echo "no add-auto-load-safe-path line for $LABS in ~/.gdbinit"
  return 1
}

# The xv6 tree to boot: XV6_TREE, else the plain lab next to setup/.
find_tree() {
  local d
  for d in "${XV6_TREE:-}" "$HERE/../xv6-run" "$HERE/../_xv6"; do
    if [ -n "$d" ] && [ -f "$d/Makefile" ] && [ -f "$d/kernel/main.c" ]; then (cd "$d" && pwd); return 0; fi
  done
  return 1
}

build_ok() {
  cp -r "$TREE" "$WORK/xv6" && cd "$WORK/xv6" && rm -rf .git || return 1
  if ! { make clean && make kernel/kernel fs.img; } >"$WORK/build.txt" 2>&1; then
    tail -n 3 "$WORK/build.txt"
    return 1
  fi
}

# Boot with make qemu, its input from /dev/null and its output in a file;
# wait (at most 120 s) for "init: starting sh" and the "$ " prompt, then
# stop QEMU. (In a terminal you quit xv6 with Ctrl-A x instead.)
boot_ok() {
  [ -f "$WORK/xv6/kernel/kernel" ] || return 1
  cd "$WORK/xv6" || return 1
  setsid make qemu </dev/null >"$WORK/boot.txt" 2>&1 &
  QEMU_PID=$!
  local i
  for i in $(seq 1 1200); do
    if grep -q '^init: starting sh' "$WORK/boot.txt" && [ "$(tail -c 2 "$WORK/boot.txt")" = '$ ' ]; then
      kill -KILL -- "-$QEMU_PID" 2>/dev/null; wait "$QEMU_PID" 2>/dev/null; QEMU_PID=""
      return 0
    fi
    kill -0 "$QEMU_PID" 2>/dev/null || break
    sleep 0.1
  done
  kill -KILL -- "-$QEMU_PID" 2>/dev/null; wait "$QEMU_PID" 2>/dev/null; QEMU_PID=""
  tail -n 3 "$WORK/boot.txt"
  return 1
}

echo "Switches -> Systems xv6 check"
echo
echo "Tools on your PATH:"
for t in qemu-system-riscv64 gdb-multiarch bc python3 riscv64-unknown-elf-gcc make; do
  check "$t" have "$t"
done
echo
echo "Tools that work:"
if have qemu-system-riscv64; then
  check "QEMU is version $QEMU_MIN or later ($(qemu_version))" qemu_ok
fi
if have gdb-multiarch; then
  check "gdb-multiarch knows RISC-V 64 ($(gdb-multiarch --version | head -1 | awk '{print $NF}'))" gdb_ok
fi
have bc && check "bc compares version numbers (xv6's Makefile uses it)" bc_ok
have python3 && check "python3 runs ($(python3 --version 2>&1 | awk '{print $2}'))" python_ok
if have riscv64-unknown-elf-gcc; then
  check "riscv64-unknown-elf-gcc builds 64-bit RISC-V kernel code ($(riscv64-unknown-elf-gcc -dumpversion))" rv64_ok
fi
check "~/.gdbinit lets gdb run the .gdbinit files in your lab folders ($LABS)" gdbinit_ok

echo
echo "xv6:"
if TREE="$(find_tree)"; then
  if have make && have riscv64-unknown-elf-gcc; then
    check "xv6 builds (a copy of $TREE)" build_ok
    if have qemu-system-riscv64; then
      check "xv6 boots in QEMU to its \$ prompt" boot_ok
    fi
  fi
else
  printf '  SKIP  %s\n' "build and boot xv6: no xv6 tree found (looked for $HERE/../xv6-run)."
  printf '        %s\n' "Get the labs first (git pull in ~/labs), or run: XV6_TREE=<an xv6 folder> bash $0"
fi

echo
echo "Passed: $PASS   Failed: $FAILS"
if [ "$FAILS" -ne 0 ]; then
  echo "Something failed. Run install.sh, then install-xv6.sh, then this check."
fi
exit "$FAILS"
