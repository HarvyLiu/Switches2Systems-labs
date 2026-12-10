#!/usr/bin/env bash
# check.sh: compares your answers.txt with what objdump finds in YOUR build
# (./sum at -O0 and sum-O1.o at -O1). Run it with: make test
# Prints one PASS or FAIL line per answer; exits 1 if any answer is wrong.

OBJDUMP=${OBJDUMP:-objdump}
failures=0

# The text after "name =" in answers.txt, without spaces at the ends.
answer() {
  sed -n "s/^$1[[:space:]]*=[[:space:]]*//p" answers.txt | head -n 1 | sed 's/[[:space:]]*$//'
}

# One function's instructions from objdump: "address: mnemonic operands".
listing() {
  "$OBJDUMP" -d --no-show-raw-insn "$1" | awk -v f="<$2>:" '$2 == f { on = 1; next } on && NF == 0 { exit } on'
}

# Lower case, no spaces, no < or >.
norm() {
  printf '%s' "$1" | tr 'A-Z' 'a-z' | tr -d ' \t<>'
}

report() { # report <name> <ok?> <hint>
  local got
  got=$(answer "$1")
  if [ -z "$got" ]; then
    echo "FAIL  $1: no answer yet"
    failures=$((failures + 1))
  elif [ "$2" = yes ]; then
    echo "PASS  $1: $got"
  else
    echo "FAIL  $1: \"$got\" is not what your machine shows. $3"
    failures=$((failures + 1))
  fi
}

main_code=$(listing sum main)
max_code=$(listing sum max)
max_o1=$(listing sum-O1.o max)
if [ -z "$main_code" ] || [ -z "$max_code" ] || [ -z "$max_o1" ]; then
  echo "FAIL  could not read main and max with $OBJDUMP: run make first"
  exit 1
fi

# 1. The instruction in main whose target is <max>.
call_line=$(printf '%s\n' "$main_code" | awk '$NF == "<max>" { print; exit }')
want_call=$(printf '%s\n' "$call_line" | awk '{ print $2 }')
ok=no; [ "$(norm "$(answer call)")" = "$want_call" ] && ok=yes
report call $ok "Find the line in main that names max."

# 2. The first conditional jump (x86-64: j.. but not jmp) or branch (ARM64: b.cond) in max.
#    gcc's .s file writes ARM64's b.le as ble, so a dot does not matter.
want_branch=$(printf '%s\n' "$max_code" | awk '($2 ~ /^j/ && $2 != "jmp") || $2 ~ /^b\./ { print $2; exit }')
ok=no; [ "$(norm "$(answer branch)" | tr -d .)" = "$(printf '%s' "$want_branch" | tr -d .)" ] && ok=yes
report branch $ok "It comes right after the compare in max."

# 3. The return address: the instruction after the call, as main+N (N in decimal, as gdb prints it).
main_start=$("$OBJDUMP" -d sum | awk '$2 == "<main>:" { print $1; exit }')
after_call=$(printf '%s\n' "$main_code" | awk -v c="$call_line" 'found { sub(":", "", $1); print $1; exit } $0 == c { found = 1 }')
want_ret=$(( 16#$after_call - 16#$main_start ))
got_ret=$(norm "$(answer return_to)")
case "$got_ret" in
  main+0x*) got_ret="main+$(( 16#${got_ret#main+0x} ))" ;;
esac
ok=no; [ "$got_ret" = "main+$want_ret" ] && ok=yes
report return_to $ok "Use the gdb command from the chapter, right after the stepi into max."

# 4. The conditional move (x86-64 cmov..) or select (ARM64 csel) in max at -O1.
want_o1=$(printf '%s\n' "$max_o1" | awk '$2 ~ /^cmov/ || $2 ~ /^csel/ { print $2; exit }')
ok=no; [ -n "$want_o1" ] && [ "$(norm "$(answer o1_max)")" = "$want_o1" ] && ok=yes
report o1_max $ok "Look at max in sum-O1.s: which instruction is new?"

echo "Passed: $((4 - failures)) of 4"
[ "$failures" -eq 0 ]
