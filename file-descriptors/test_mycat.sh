#!/usr/bin/env bash
# test_mycat.sh: checks ./mycat_san (mycat built with the sanitizers) against
# what cat does. One line per test; exits 1 if any test fails.
# Run it with `make test`.

prog="$PWD/mycat_san"
# A mycat that wrongly reads descriptor 0 must not wait for the keyboard:
# every test that wants standard input gives its own.
exec < /dev/null
# Every run of mycat gets 5 seconds; timeout stops it and exits 124.
limit=5
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp notes.txt hello.c "$tmp"/
cd "$tmp" || exit 1
seq 1 3000 > big.txt
: > empty.txt

passed=0
failed=0
check() { # name, then the test's result (0 = ok), then a detail for a failure
  if [ "$rc" -eq 124 ]; then # a run that timeout had to stop fails, whatever it printed
    echo "FAIL  $1: still running after $limit seconds, so the test stopped it: does the loop stop when read returns 0?"
    failed=$((failed + 1))
  elif [ "$2" -eq 0 ]; then
    echo "PASS  $1"
    passed=$((passed + 1))
  else
    echo "FAIL  $1: $3"
    failed=$((failed + 1))
  fi
}

# Run mycat; its stdout goes to out, its stderr to err, its exit status to rc.
run() { timeout "$limit" "$prog" "$@" > out 2> err; rc=$?; }

printf 'hello\n' | timeout "$limit" "$prog" > out 2> err; rc=$?
cmp -s out <(printf 'hello\n'); check "stdin: one line" $? "expected hello, got: $(head -c 60 out)"

run < /dev/null
[ ! -s out ] && [ $rc -eq 0 ]; check "stdin: empty input gives nothing, exit 0" $? "exit $rc, $(wc -c < out) bytes of output"

run < big.txt
cmp -s out big.txt; check "stdin: big.txt, more than one buffer" $? "the output differs from big.txt ($(wc -c < out) bytes)"

(printf 'abc'; sleep 0.3; printf 'defgh\n') | timeout "$limit" "$prog" > out 2> err; rc=$?
cmp -s out <(printf 'abcdefgh\n'); check "stdin: a pipe that delivers abc, then defgh" $? "got [$(head -c 60 out)]: does the loop stop at a short read instead of at 0?"

run notes.txt
cmp -s out notes.txt && [ $rc -eq 0 ]; check "one file: notes.txt" $? "the output differs from notes.txt, or exit $rc"

run big.txt
cmp -s out big.txt; check "one file: big.txt, more than one buffer" $? "the output differs from big.txt ($(wc -c < out) bytes)"

run notes.txt hello.c
cmp -s out <(cat notes.txt hello.c) && [ $rc -eq 0 ]; check "two files, in order" $? "the output is not notes.txt then hello.c, or exit $rc"

run empty.txt
[ ! -s out ] && [ $rc -eq 0 ]; check "an empty file gives nothing, exit 0" $? "exit $rc, $(wc -c < out) bytes of output"

run nosuch.txt
grep -qx 'nosuch.txt: No such file or directory' err && [ $rc -eq 1 ]; check "missing file: message and exit 1" $? "exit $rc, stderr: [$(head -c 80 err)]"

run notes.txt nosuch.txt hello.c
cmp -s out <(cat notes.txt hello.c) && [ $rc -eq 1 ]; check "missing file in the middle: the others still copied, exit 1" $? "exit $rc, $(wc -c < out) bytes of output"

timeout "$limit" "$prog" notes.txt > /dev/full 2> err; rc=$?
grep -qx 'notes.txt: No space left on device' err && [ $rc -eq 1 ]; check "a write that fails (/dev/full): message and exit 1" $? "exit $rc, stderr: [$(head -c 80 err)]"

echo "$passed of $((passed + failed)) passed"
[ "$failed" -eq 0 ]
