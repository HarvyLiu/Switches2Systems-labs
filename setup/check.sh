#!/usr/bin/env bash
# Switches -> Systems: check that every tool from install.sh works.
# Prints OK or FAIL for each item, then a summary. Exit status is the number of FAILs.
#
#   bash check.sh
set -u   # no pipefail: in "prog | grep" only grep decides the result

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cd "$WORK"

PASS=0
FAILS=0

# check "label" command...  -> runs the command quietly, prints OK or FAIL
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

cat > hello.c <<'EOF'
#include <stdio.h>
int main(void) { printf("hello\n"); return 3; }
EOF

cat > crash.c <<'EOF'
int main(void) { int *p = 0; *p = 42; return 0; }
EOF

cat > overflow.c <<'EOF'
#include <stdlib.h>
int main(void) { int *a = malloc(4 * sizeof *a); a[4] = 1; free(a); return 0; }
EOF

cat > signed.c <<'EOF'
#include <limits.h>
#include <stdio.h>
int main(int argc, char **argv) { (void)argv; int x = INT_MAX; x += argc; printf("%d\n", x); return 0; }
EOF

cat > leak.c <<'EOF'
#include <stdlib.h>
int main(void) { void *p = malloc(16); (void)p; return 0; }
EOF

cat > collatz.c <<'EOF'
int steps(unsigned n) { int s = 0; while (n != 1) { n = (n % 2) ? 3 * n + 1 : n / 2; s++; } return s; }
EOF

printf 'all: hello\nhello: hello.c\n\tgcc -o hello hello.c\n' > Makefile

gcc_is_13()      { gcc -dumpversion | grep -q '^13'; }
hello_runs()     { gcc -Wall -Wextra -o hello hello.c && [ "$(./hello)" = hello ]; }
exit_status()    { ./hello >/dev/null; [ $? -eq 3 ]; }
four_stages()    { gcc -E hello.c -o hello.i && gcc -S hello.i -o hello.s && gcc -c hello.s -o hello.o && gcc hello.o -o hello2 && [ "$(./hello2)" = hello ]; }
binutils_ok()    { ar rcs libc1.a hello.o && nm hello.o | grep -q ' T main' && objdump -d hello.o | grep -q '<main>:'; }
make_ok()        { rm -f hello && make -s && [ -x hello ] && make -q; }
gdb_ok()         { gcc -g -O0 -o crash crash.c && gdb -q -batch -ex run -ex bt ./crash 2>&1 | grep -q 'SIGSEGV'; }
git_ok()         { git --version && git init -q repo; }
# A minimized image swaps man for a stub that prints a notice, so look for the real page files.
man_ok()         { local p q; p="$(man -w 3 printf 2>/dev/null)"; q="$(man -w gcc 2>/dev/null)"; [ -f "$p" ] && [ -f "$q" ]; }
asan_ok()        { gcc -g -fsanitize=address -o ov overflow.c && ! ./ov 2>asan.txt; grep -q 'heap-buffer-overflow' asan.txt; }
ubsan_ok()       { gcc -g -fsanitize=undefined -o so signed.c && ./so 2>ub.txt >/dev/null; grep -q 'signed integer overflow' ub.txt; }
lsan_ok()        { gcc -g -fsanitize=address -o lk leak.c && ! ./lk 2>lk.txt; grep -q 'detected memory leaks' lk.txt; }
valgrind_ok()    { gcc -g -O0 -o lk2 leak.c && valgrind --leak-check=full ./lk2 2>&1 | grep -q 'definitely lost: 16 bytes'; }
# strace writes its trace to stderr; -qq hides the attach and exit lines.
strace_ok()      { gcc -O0 -o hello3 hello.c && strace -f -qq -e trace=execve ./hello3 2>&1 | grep -q '^execve("./hello3"'; }
rv32_ok()        { riscv64-unknown-elf-gcc -march=rv32im -mabi=ilp32 -O2 -c collatz.c -o collatz.o \
                   && riscv64-unknown-elf-objdump -f collatz.o | grep -q 'elf32-littleriscv'; }

echo "Switches -> Systems toolchain check"
echo
echo "Tools on your PATH:"
for t in gcc make gdb git man ar nm objdump valgrind strace riscv64-unknown-elf-gcc xxd file; do
  check "$t" have "$t"
done
echo
echo "Tools that work:"
if have gcc; then
  check "gcc is version 13 ($(gcc -dumpversion))" gcc_is_13
  check "compile and run a C program" hello_runs
  check "read an exit status (expect 3)" exit_status
  check "gcc -E, -S, -c and link, one stage at a time" four_stages
  check "ar, nm and objdump read an object file" binutils_ok
fi
have make && have gcc && check "make builds from a Makefile" make_ok
have gdb && have gcc && check "gdb runs a program and reports SIGSEGV" gdb_ok
have git && check "git creates a repository" git_ok
have man && check "man pages: man 3 printf, man gcc" man_ok
if have gcc; then
  check "AddressSanitizer finds a heap overflow" asan_ok
  check "LeakSanitizer finds a leak" lsan_ok
  check "UndefinedBehaviorSanitizer finds signed overflow" ubsan_ok
fi
have valgrind && have gcc && check "valgrind finds a 16-byte leak" valgrind_ok
have strace && have gcc && check "strace shows a program's execve call" strace_ok
have riscv64-unknown-elf-gcc && check "cross-compiler builds RV32 (rv32im, ilp32)" rv32_ok

echo
echo "Passed: $PASS   Failed: $FAILS"
if [ "$FAILS" -ne 0 ]; then
  if [ -e /etc/dpkg/dpkg.cfg.d/excludes ] || [ -e /usr/bin/man.REAL ]; then
    echo "Note: this is a minimized image, which leaves out man pages (run: sudo unminimize)."
  fi
  echo "Something failed. See the troubleshooting appendix, then run install.sh again."
fi
exit "$FAILS"
