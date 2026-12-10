#!/usr/bin/env bash
# tests/check.sh: the tests of the kernel project. make runs them:
#   make test-user       user     checkpoint 1: U-mode and PMP (TODO user)
#   make test-syscall    syscall  checkpoint 2: system calls (TODO syscall)
#   make test-tasks      tasks    checkpoint 3: round robin (TODO tasks)
#   make test            all three
# Directly: bash tests/check.sh user syscall tasks
#
# Every program runs on your emulator, $EMU (make passes it), as
#   $EMU -u -r -n STEPS build/NAME.text.bin build/NAME.data.bin
# -u gives the machine U-mode and PMP (the Part 21 stage of labs/emu), and
# -r prints the register dump after the console. The tests compare the
# console of the probe programs and of hello with tests/NAME.out, which the
# course's browser simulator printed for the same program. For build/tasks
# and build/hog, where the exact order of the lines depends on how many
# steps your kernel takes, they check what must be true of any round robin
# kernel instead.

set -u
EMU=${EMU:-../emu/emu}
TIMEOUT=60
STEPS=1000000
DUMP_LINES=62 # pc, x0-x31, 8 CSRs, priv, pmpcfg0-3, pmpaddr0-15

passed=0
failed=0
pass() { echo "PASS  $1"; passed=$((passed + 1)); }
fail() { echo "FAIL  $1"; failed=$((failed + 1)); }
detail() { sed 's/^/        /'; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

have_emu() {
  if command -v "$EMU" >/dev/null 2>&1; then return 0; fi
  if [ -z "${emu_told:-}" ]; then
    fail "no emulator at $EMU: say where yours is with make test EMU=path, or in config.mk (see README.md)"
    emu_told=1
  fi
  return 1
}

# run NAME [STEPS]: run build/NAME on the emulator. Sets status (its exit
# status), and the files $work/NAME.console, .dump and .stderr. Returns 1
# (after a FAIL) if the emulator did not run it with -u.
run() {
  local name=$1 steps=${2:-$STEPS} out=$work/$1.stdout
  timeout $TIMEOUT "$EMU" -u -r -n "$steps" "build/$name.text.bin" "build/$name.data.bin" > "$out" 2> "$work/$name.stderr"
  status=$?
  if [ $status -eq 124 ]; then
    fail "$name did not stop within $TIMEOUT seconds"
    return 1
  fi
  # The dump is the last DUMP_LINES lines. If the console did not end with a
  # newline, the first of them starts with the console's last characters.
  awk -v n=$DUMP_LINES -v con="$work/$name.console" -v dump="$work/$name.dump" '
    { line[NR] = $0 }
    END {
      printf "" > con; printf "" > dump
      first = NR - n + 1
      if (first < 1) { for (i = 1; i <= NR; i++) print line[i] > con; exit }
      for (i = 1; i < first; i++) print line[i] > con
      p = index(line[first], "pc = 0x")
      if (p > 1) printf "%s", substr(line[first], 1, p - 1) > con
      print substr(line[first], p > 0 ? p : 1) > dump
      for (i = first + 1; i <= NR; i++) print line[i] > dump
    }' "$out"
  if [ $status -eq 2 ] && grep -q 'usage' "$work/$name.stderr"; then
    fail "your emulator does not take -u: add the Part 21 stage of labs/emu first (user.c, make test there)"
    return 1
  fi
  if ! grep -q '^priv = 0x' "$work/$name.dump"; then
    fail "the register dump of $name has no priv line: with -u, print_csrs adds priv, pmpcfg0-3 and pmpaddr0-15 (labs/emu, Part 21)"
    detail < "$work/$name.stderr"
    return 1
  fi
  return 0
}

# dumped NAME REG: the value of one line of NAME's dump, such as 0x00000003.
dumped() { awk -v r="$2" '$1 == r && $2 == "=" { print $3; exit }' "$work/$1.dump"; }

# Hints from what a run printed, for a FAIL.
hints() {
  local name=$1 con=$work/$1.console
  local v
  v=$(dumped "$name" pmpcfg0)
  if [ "$v" = 0x00000000 ]; then
    echo "at the end pmpcfg0 is 0, so no PMP entry is on: kmain() must set entries 0 and 1"
  fi
  v=$(dumped "$name" pmpaddr0)
  if [ "$v" = 0x00000000 ]; then
    echo "at the end pmpaddr0 is 0: run() must write the task's pmpaddr0 and pmpaddr1, from napot()"
  fi
  # Only while a task runs (priv = 0) must mscratch hold a kernel stack top.
  # Inside the kernel, trap.s's csrrw has left the task's own sp there, and
  # a run that ends in the kernel never goes through run() again.
  v=$(dumped "$name" mscratch)
  if [ "$(dumped "$name" priv)" = 0x00000000 ] && [ -n "$v" ] && { [ $((v)) -lt $((0x20000)) ] || [ $((v)) -ge $((0x30000)) ]; }; then
    echo "at the end mscratch is $v, not the top of a kernel stack (0x00020000 to 0x0002ffff): run() must set it, or trap.s's csrrw has no stack to switch to"
  fi
  if grep -q 'kernel panic' "$con"; then
    echo "the kernel itself trapped (kernel panic): mepc is the kernel instruction (make dump PROG=$name)"
  fi
  if grep -qE 'killed: mcause 0x00000001, mtval 0x00000000' "$con"; then
    echo "the task started at address 0: task_init must put the task's first instruction in frame[REG_PC]"
  fi
  if grep -qE 'killed: mcause 0x00000001, mtval 0x0001[234]000' "$con"; then
    echo "the task's first instruction cannot be fetched: PMP entry 0 must give it its code (napot(), pmpaddr0, pmpcfg0)"
  fi
  if grep -qE 'killed: mcause 0x0000000[57], mtval 0x0003' "$con"; then
    echo "the task cannot use its own memory: PMP entry 1 must give it its memory slot (napot(), pmpaddr1, pmpcfg0)"
  fi
  if [ "${status:-0}" -eq 1 ] && grep -q 'step limit\|too many steps\|stopped' "$work/$name.stderr"; then
    echo "the run did not stop by itself: a trap that repeats forever? run() must set mscratch, and a system call must move mepc past its ecall"
  fi
  if [ ! -s "$con" ]; then
    echo "it printed nothing; your emulator said:"
    sed 's/^/  /' "$work/$name.stderr"
  fi
}

# same_console NAME WHAT: the console must equal tests/NAME.out.
same_console() {
  local name=$1 what=$2
  if cmp -s "$work/$name.console" "tests/$name.out"; then
    pass "$what"
    return 0
  fi
  fail "$what: the console differs from tests/$name.out"
  {
    hints "$name"
    echo "--- expected (tests/$name.out)"
    cat "tests/$name.out"
    echo "--- yours"
    head -c 2000 "$work/$name.console"
    echo
  } | detail
  return 1
}

# ------------------------------------------------------------------ user

check_user() {
  have_emu || return
  local p what
  for p in probe-user probe-code probe-kernel probe-next probe-console; do
    case $p in
      probe-user) what="probe-user: the task runs in U-mode, where reading mstatus kills it (mcause 2)" ;;
      probe-code) what="probe-code: the task may not store to its own code (mcause 7)" ;;
      probe-kernel) what="probe-kernel: the task may not store to the kernel's memory (mcause 7)" ;;
      probe-next) what="probe-next: the task may not read task 2's slot, so its region is 4 KiB (mcause 5)" ;;
      probe-console) what="probe-console: the task may not store to the console itself (mcause 7)" ;;
    esac
    run "$p" || return
    same_console "$p" "user: $what"
  done
  local priv
  priv=$(dumped probe-console priv)
  if [ "$priv" = 0x00000003 ] && [ "$status" -eq 0 ]; then
    pass "user: the kernel stops the machine in M-mode (priv = 0x00000003), with exit status 0"
  else
    fail "user: probe-console should end in M-mode with exit status 0 (halt(0)); priv = ${priv:-?}, exit status $status"
  fi
}

# ------------------------------------------------------------------ syscall

check_syscall() {
  have_emu || return
  run hello || return
  same_console hello "syscall: hello: putc, puts, exit and write, which refuses every buffer that is not the task's"
}

# ------------------------------------------------------------------ tasks

# lines_in_order FILE PATTERN...: does FILE have lines matching each pattern, in order?
lines_in_order() {
  local file=$1 at=0 n
  shift
  for pat in "$@"; do
    n=$(awk -v from="$at" -v pat="$pat" 'NR > from && $0 ~ pat { print NR; exit }' "$file")
    [ -n "$n" ] || return 1
    at=$n
  done
}

first_line() { grep -n -m1 -E "$2" "$1" | cut -d: -f1; }
last_line() { grep -n -E "$2" "$1" | tail -n 1 | cut -d: -f1; }

check_tasks() {
  have_emu || return
  run tasks || return
  local con=$work/tasks.console f1 l1 f2 l2 v

  if [ "$(head -n 1 "$con")" = "kernel: 3 tasks" ] && [ "$(tail -n 1 "$con")" = "kernel: all tasks are done" ] && [ "$status" -eq 0 ]; then
    pass "tasks: build/tasks starts 3 tasks, ends with 'kernel: all tasks are done' and exit status 0"
  else
    fail "tasks: build/tasks should print 'kernel: 3 tasks' first and 'kernel: all tasks are done' last, and exit with status 0 (it exited with $status)"
    { hints tasks; echo "--- yours"; head -c 3000 "$con"; echo; } | detail
  fi

  if lines_in_order "$con" '^task 1: line 1$' '^task 1: line 2$' '^task 1: line 3$' '^task 1: line 4$' '^task 1: line 5$' \
      '^task 1: my counter is at 0x0003[0-9a-f][0-9a-f][0-9a-f][0-9a-f]$' \
    && lines_in_order "$con" '^task 2: line 5$' '^task 2: line 4$' '^task 2: line 3$' '^task 2: line 2$' '^task 2: line 1$' \
      '^task 2: my counter is at 0x00031[0-9a-f][0-9a-f][0-9a-f]$'; then
    pass "tasks: tasks 1 and 2 print all their lines, in order"
  else
    fail "tasks: tasks 1 and 2 should each print their five lines and where their counter is, in order"
    { hints tasks; echo "--- yours"; head -c 3000 "$con"; echo; } | detail
  fi

  f1=$(first_line "$con" '^task 1: ')
  l1=$(last_line "$con" '^task 1: line ')
  f2=$(first_line "$con" '^task 2: ')
  l2=$(last_line "$con" '^task 2: line ')
  if [ -n "$f1" ] && [ -n "$f2" ] && [ -n "$l1" ] && [ -n "$l2" ] && [ "$f2" -lt "$l1" ] && [ "$f1" -lt "$l2" ]; then
    pass "tasks: their lines are mixed: the timer takes turns between them"
  elif [ -z "$f2" ]; then
    fail "tasks: task 2 never printed: does next_task() find the next READY task?"
  else
    fail "tasks: one task printed all its lines before the other printed its first: does the timer interrupt switch tasks (set_timer, mie, the timer case in trap)?"
  fi

  if grep -qx "task 3: write() of the kernel's memory answers -1" "$con" \
    && grep -qx 'task 3 killed: mcause 0x00000007, mtval 0x00020000' "$con" \
    && ! grep -q 'the store worked' "$con"; then
    pass "tasks: task 3 is refused the kernel's memory, then killed by its store (mcause 7)"
  else
    fail "tasks: task 3 should be told -1, then be killed with 'task 3 killed: mcause 0x00000007, mtval 0x00020000'"
  fi

  local want got bad=""
  for want in priv=0x00000003 mcause=0x00000008 mie=0x00000080 pmpcfg0=0x00001b1d; do
    got=$(dumped tasks "${want%%=*}")
    [ "$got" = "${want#*=}" ] || bad="$bad ${want%%=*} = ${got:-?} (want ${want#*=});"
  done
  if [ -z "$bad" ]; then
    pass "tasks: the final dump: priv 3 (M), mcause 8 (the last exit), mie 0x80 (MTIE), pmpcfg0 0x00001b1d (two NAPOT entries)"
  else
    fail "tasks: the final dump:$bad"
  fi

  run hog 300000 || return
  con=$work/hog.console
  if lines_in_order "$con" '^task 2: line 5$' '^task 2: line 1$' '^task 2: my counter is at 0x00031[0-9a-f][0-9a-f][0-9a-f]$'; then
    pass "tasks: hog: task 2 finishes although task 1 never gives the CPU back"
  else
    fail "tasks: hog: task 1 loops forever, so task 2 can finish only if the timer takes the CPU away from task 1"
    { hints hog; echo "--- yours"; head -c 2000 "$con"; echo; } | detail
  fi
}

# ------------------------------------------------------------------ main

[ $# -gt 0 ] || set -- user syscall tasks
for t in "$@"; do
  case $t in
    user) check_user ;;
    syscall) check_syscall ;;
    tasks) check_tasks ;;
    *) echo "unknown test: $t (user, syscall, tasks)"; exit 2 ;;
  esac
done

echo "$passed passed, $failed failed."
[ $failed -eq 0 ]
