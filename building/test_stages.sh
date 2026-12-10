# test_stages.sh: checks the four files that stages.sh made.
# Prints one line per stage; exits 1 if any stage is missing or wrong.

failures=0
pass() { echo "PASS  $1"; }
fail() { echo "FAIL  $1"; failures=$((failures + 1)); }

# 1. Preprocessing: the headers are pasted in and START is replaced.
if [ ! -f collatz.i ]; then
  fail "collatz.i: not made (is your gcc -E line in stages.sh?)"
elif grep -q '^#include' collatz.i; then
  fail "collatz.i: still has #include lines (was it made with -E?)"
elif ! grep -q 'collatz_steps(27)' collatz.i; then
  fail "collatz.i: START was not replaced by 27"
else
  pass "collatz.i: preprocessed (headers pasted in, START is 27)"
fi

# 2. Compilation proper: assembly text, with the noise flags.
if [ ! -f collatz.s ]; then
  fail "collatz.s: not made (is your gcc -S line in stages.sh?)"
elif ! grep -q '^collatz_steps:' collatz.s; then
  fail "collatz.s: no collatz_steps: label (is it assembly made by gcc -S?)"
elif grep -q '\.cfi_' collatz.s; then
  fail "collatz.s: still has .cfi_ lines (add -fno-asynchronous-unwind-tables; on ARM64 also -fno-unwind-tables)"
elif grep -q 'endbr64' collatz.s; then
  fail "collatz.s: still has endbr64 (add -fcf-protection=none)"
else
  pass "collatz.s: assembly without the noise"
fi

# 3. Assembly: an object file, not yet a program.
if [ ! -f collatz.o ]; then
  fail "collatz.o: not made (is your gcc -c line in stages.sh?)"
elif ! file collatz.o | grep -q 'relocatable'; then
  fail "collatz.o: not an object file (make it with gcc -c)"
else
  pass "collatz.o: an object file"
fi

# 4. Linking: a program that runs.
if [ ! -f collatz ]; then
  fail "collatz: not made (is your link line, gcc collatz.o -o collatz, in stages.sh?)"
elif [ "$(./collatz)" != "27 takes 111 steps" ]; then
  fail "collatz: did not print 27 takes 111 steps"
else
  pass "collatz: links and prints 27 takes 111 steps"
fi

if [ "$failures" -eq 0 ]; then
  echo "All 4 stages pass."
else
  echo "$failures of 4 stages not passed yet."
  exit 1
fi
