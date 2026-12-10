#!/usr/bin/env bash
# tests/check.sh: the tests of the bare-metal lab. make runs them:
#   make test-mmio        mmio      volatile device pointers (console.c)
#   make test-sections    sections  link.ld puts every section in its place
#   make test-startup     startup   start.s, mem.c and the exit device
#   make test-project     project   primes and the sprite
#   make test             all four
# Directly: bash tests/check.sh mmio sections startup project
#
# The tests that run programs call your emulator, $EMU (make passes it), as
#   $EMU NAME.text.bin NAME.data.bin NAME.screen.bin
# and compare what it prints with tests/NAME.out, which the course's browser
# simulator printed for the same program. Anything your emulator prints
# after that (such as a register dump) is ignored.

set -u
CROSS=${CROSS:-riscv64-unknown-elf-}
EMU=${EMU:-../emu/emu}
NM=${CROSS}nm
OBJDUMP=${CROSS}objdump
TIMEOUT=20

passed=0
failed=0
pass() { echo "PASS  $1"; passed=$((passed + 1)); }
fail() { echo "FAIL  $1"; failed=$((failed + 1)); }
# Indented detail lines under a FAIL.
detail() { sed 's/^/        /'; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

hex8() { printf '0x%08x' "$1"; }

# ------------------------------------------------------------------ mmio

# One function from console-O2.s, without directives.
body() { awk -v fn="$1" -f tools/showfunc.awk console-O2.s; }

check_mmio() {
  if [ ! -f console-O2.s ]; then
    fail "mmio: console-O2.s is missing (make console-O2.s)"
    return
  fi
  local n vals loop
  n=$(body stars | grep -cE '^[[:space:]]+sb[[:space:]]')
  if [ "$n" -eq 3 ]; then
    pass "mmio: stars() at -O2 stores to the console 3 times"
  else
    fail "mmio: stars() at -O2 stores to the console $n time(s), not 3: are the device pointers volatile? (make asm)"
  fi

  # The values hi() loads with li before its stores (not the address).
  vals=$(body hi | awk '$1 == "li" { split($2, a, ","); if (a[2] != "-65536") { printf "%s%s", sep, a[2]; sep = " " } }')
  n=$(body hi | grep -cE '^[[:space:]]+sb[[:space:]]')
  if [ "$n" -eq 2 ] && [ "$vals" = "104 105" ]; then
    pass "mmio: hi() at -O2 stores 'h' (104), then 'i' (105)"
  else
    fail "mmio: hi() at -O2 stores ${vals:-nothing} ($n store(s)), not 104 then 105: is CONSOLE_OUT volatile? (make asm)"
  fi

  # A loop is a branch back to a label above it. get_key's waiting loop
  # must load KEY_STATUS again on every pass.
  loop=$(body get_key | awk '
    /^\.L[A-Za-z0-9_]+:/ { lab = substr($1, 1, length($1) - 1); seen[lab] = 1; loads[lab] = 0; next }
    $1 ~ /^l[bhw]u?$/ { for (l in seen) loads[l]++ }
    $1 ~ /^(j|b[a-z]*)$/ {
      n = split($NF, p, ","); t = p[n]
      if (t in seen) { loops++; if (loads[t] == 0) stuck++ }
    }
    END { print (loops == 0 ? "none" : stuck > 0 ? "stuck" : "ok") }')
  case $loop in
    ok) pass "mmio: get_key() at -O2 reads KEY_STATUS on every pass of its loop" ;;
    stuck) fail "mmio: get_key() at -O2 loops without reading KEY_STATUS again, so it would wait forever: is KEY_STATUS volatile? (make asm)" ;;
    *) fail "mmio: get_key() at -O2 has no waiting loop (make asm FUNCS=get_key)" ;;
  esac
}

# ------------------------------------------------------------------ sections

# The address of a symbol in hello.elf, as a number; empty if undefined.
sym() {
  local a
  a=$($NM hello.elf | awk -v s="$1" '$3 == s { print $1; exit }')
  [ -n "$a" ] && echo $((16#$a))
}

# "start size" of an output section of hello.elf; empty if missing.
section() {
  local line
  line=$($OBJDUMP -h hello.elf | awk -v s="$1" '$2 == s { print $4, $3; exit }')
  [ -n "$line" ] && set -- $line && echo "$((16#$1)) $((16#$2))"
}

# Which section of hello.elf holds this address ("" if none).
section_of() {
  local addr=$1 name size vma
  while read -r name size vma; do
    if [ "$addr" -ge $((16#$vma)) ] && [ "$addr" -lt $((16#$vma + 16#$size)) ]; then
      echo "$name"
      return
    fi
  done < <($OBJDUMP -h hello.elf | awk '$1 ~ /^[0-9]+$/ { print $2, $3, $4 }')
}

in_ram() { [ -n "$1" ] && [ "$1" -ge $((0x20000)) ] && [ "$1" -lt $((0x80000)) ]; }

check_sections() {
  if [ ! -f hello.elf ]; then
    fail "sections: hello.elf is missing: does make build it?"
    return
  fi
  local a s start size te tb bs be st d

  a=$(sym _start)
  if [ "${a:-}" = $((0x10000)) ]; then
    pass "sections: _start is the first instruction, at 0x00010000"
  else
    fail "sections: _start is at $(hex8 "${a:-0}"), not 0x00010000: does .text start with *(.text.start)?"
  fi

  for s in .rodata .data .bss; do
    read -r start size <<<"$(section $s)"
    if [ -z "${start:-}" ]; then
      [ $s = .data ] && continue   # no .data at all is fine
      fail "sections: hello.elf has no $s section: add one to SECTIONS in link.ld"
    elif in_ram "$start"; then
      pass "sections: $s is in RAM, at $(hex8 "$start")"
    else
      fail "sections: $s is at $(hex8 "$start"), outside RAM (0x00020000 to 0x0007ffff): put it in RAM with > RAM"
    fi
  done

  for pair in greeting:.rodata counter:.data zeros:.bss; do
    local name=${pair%%:*} want=${pair#*:} got
    a=$(sym "$name")
    got=$(section_of "${a:-0}")
    if [ "$got" = "$want" ]; then
      pass "sections: $name is in $want, at $(hex8 "$a")"
    else
      fail "sections: $name is at $(hex8 "${a:-0}"), in ${got:-no section}, not in $want"
    fi
  done

  te=$(sym __text_end)
  tb=$(wc -c < hello.text.bin)
  if [ -z "$te" ]; then
    fail "sections: __text_end is not defined: link.ld defines it at the end of .text"
  elif [ "$te" -eq $((0x10000 + tb)) ]; then
    pass "sections: __text_end is $(hex8 "$te"), just after the last instruction"
  else
    fail "sections: __text_end is $(hex8 "$te"), but hello.text.bin ends at $(hex8 $((0x10000 + tb)))"
  fi

  bs=$(sym __bss_start)
  be=$(sym __bss_end)
  if [ -z "$bs" ] || [ -z "$be" ]; then
    fail "sections: __bss_start and __bss_end must both be defined, around the .bss sections"
  else
    a=$(sym zeros)
    if [ $((bs % 4)) -eq 0 ] && [ $((be % 4)) -eq 0 ] && [ "${a:-0}" -ge "$bs" ] && [ "${a:-0}" -lt "$be" ]; then
      pass "sections: __bss_start $(hex8 "$bs") and __bss_end $(hex8 "$be") are multiples of 4, around zeros"
    else
      fail "sections: __bss_start $(hex8 "$bs") and __bss_end $(hex8 "$be") must be multiples of 4 (ALIGN(4)), with zeros between them"
    fi
    d=$(wc -c < hello.data.bin)
    if [ "$d" -gt 0 ] && [ $((0x20000 + d)) -le "$bs" ]; then
      pass "sections: hello.data.bin ($d bytes) holds .rodata and .data and stops before .bss"
    else
      fail "sections: hello.data.bin is $d bytes, which should be more than 0 and end before __bss_start: is .bss (NOLOAD)?"
    fi
  fi

  st=$(sym __stack_top)
  if [ "${st:-}" = $((0x80000)) ]; then
    pass "sections: __stack_top is 0x00080000"
  else
    fail "sections: __stack_top is ${st:+$(hex8 "$st")}${st:-not defined}, not 0x00080000"
  fi

  if [ -f hello.map ] && grep -q 'zeros' hello.map; then
    pass "sections: hello.map shows where zeros went"
  else
    fail "sections: hello.map is missing or does not list zeros (-Wl,-Map=hello.map)"
  fi
}

# ------------------------------------------------------------------ running

have_emu() {
  if command -v "$EMU" >/dev/null 2>&1; then return 0; fi
  if [ -z "${emu_told:-}" ]; then
    fail "no emulator at $EMU: say where yours is with make test EMU=path, or in config.mk (see README.md)"
    emu_told=1
  fi
  return 1
}

# run NAME [DATAFILE]: runs NAME on the emulator. Sets out (stdout file),
# screen (screen file) and status (its exit status).
run() {
  local name=$1 data=${2:-$1.data.bin}
  out=$work/$name.stdout
  screen=$work/$name.screen.bin
  rm -f "$screen"
  timeout $TIMEOUT "$EMU" "$name.text.bin" "$data" "$screen" > "$out" 2> "$work/$name.stderr"
  status=$?
  if [ $status -eq 124 ]; then
    echo "      ($name did not stop within $TIMEOUT seconds)"
  fi
}

# Does $out start with the bytes of the file $1? If not, show the difference.
console_is() {
  local n
  n=$(wc -c < "$1")
  if head -c "$n" "$out" | cmp -s - "$1"; then return 0; fi
  {
    echo "--- expected ($1)"
    cat "$1"
    echo "--- yours"
    head -c 2000 "$out"
    echo
  } > "$work/diff"
  return 1
}

show_diff() { detail < "$work/diff"; }

check_startup() {
  local block line bs be fill
  block=$($OBJDUMP -d hello.elf 2>/dev/null | awk '/<_start>:$/ { s = 1; next } s && /^$/ { exit } s')
  if printf '%s\n' "$block" | grep -qE $'\t(lui|auipc|addi|mv|li)\tsp,'; then
    pass "startup: _start sets sp before any C runs"
  else
    fail "startup: _start does not set sp (objdump -d hello.elf): la sp, __stack_top"
  fi

  line=$(grep -n 'squares\[64\] = {0}' hello.c | cut -d: -f1)
  if make --no-print-directory -s hello-nomem CROSS="$CROSS" > "$work/nomem" 2>&1; then
    fail "startup: hello linked without mem.o, but it should need memset"
  elif grep -q "hello.c:$line:.*undefined reference to \`memset'" "$work/nomem"; then
    pass "startup: without mem.o, ld stops at hello.c:$line: undefined reference to \`memset'"
  else
    fail "startup: without mem.o, ld should stop at hello.c:$line with undefined reference to \`memset'; it said:"
    detail < "$work/nomem"
  fi

  have_emu || return

  run answer
  if [ $status -eq 42 ]; then
    pass "startup: answer exits with status 42 (main's result, through EXIT)"
  else
    fail "startup: answer exits with status $status, not 42: does start.s store a0 to EXIT (0xFFFF000C) with sw, and does your emulator exit with that word?"
  fi

  run hello
  if console_is tests/hello.out && [ $status -eq 0 ]; then
    pass "startup: hello prints tests/hello.out and exits with status 0"
  else
    fail "startup: hello should print tests/hello.out and exit with status 0 (it exited with $status)"
    show_diff
  fi

  # The emulator starts with RAM full of zeros, so .bss looks zeroed even
  # when start.s does nothing. This run fills .bss with 0x2a bytes ('*')
  # first, by making the data file longer: start.s must zero them.
  bs=$(sym __bss_start)
  be=$(sym __bss_end)
  if [ -n "$bs" ] && [ -n "$be" ]; then
    fill=$((be - 0x20000 - $(wc -c < hello.data.bin)))
    { cat hello.data.bin; head -c "$fill" /dev/zero | tr '\0' '*'; } > "$work/hello.dirty.data.bin"
    run hello "$work/hello.dirty.data.bin"
    if console_is tests/hello.out && [ $status -eq 0 ]; then
      pass "startup: hello still prints zeros when .bss starts full of 0x2a bytes"
    else
      fail "startup: with .bss full of 0x2a bytes at the start, hello prints other zeros: does start.s zero every word from __bss_start to __bss_end?"
      show_diff
    fi
  else
    fail "startup: cannot test the .bss zeroing: __bss_start or __bss_end is not defined"
  fi

  run memtest
  if console_is tests/memtest.out && [ $status -eq 0 ]; then
    pass "startup: memtest: memset, memcpy, memmove and memcmp pass every check"
  else
    fail "startup: memtest should print tests/memtest.out and exit with status 0 (it exited with $status)"
    show_diff
  fi
}

# The screen a sprite.c should draw, from the colors in its table.
expected_screen() {
  awk '/sprite\[8\]\[8\]/ { on = 1; next }
       on && /^};/ { exit }
       on { while (match($0, /0x[0-9A-Fa-f]+/)) { print tolower(substr($0, RSTART + 2, RLENGTH - 2)); $0 = substr($0, RSTART + RLENGTH) } }' sprite.c > "$work/colors"
  [ "$(wc -l < "$work/colors")" -eq 64 ] || return 1
  awk '{ t = "00000000" $0; t = substr(t, length(t) - 7); c[NR - 1] = substr(t, 7, 2) substr(t, 5, 2) substr(t, 3, 2) substr(t, 1, 2) }
       END { for (y = 0; y < 32; y++) { for (x = 0; x < 32; x++) printf "%s", c[int(y / 4) * 8 + int(x / 4)]; print "" } }' "$work/colors" \
    | xxd -r -p > "$work/sprite.expected"
}

pixel() { od -An -tx4 -j $(($2 * 4)) -N4 "$1" | tr -d ' '; }

check_project() {
  have_emu || return

  run primes
  if console_is tests/primes.out && [ $status -eq 0 ]; then
    pass "project: primes prints tests/primes.out and exits with status 0"
  else
    fail "project: primes should print tests/primes.out and exit with status 0 (it exited with $status)"
    show_diff
  fi

  run sprite
  if ! expected_screen; then
    fail "project: the sprite table in sprite.c should hold 64 colors such as 0x00ffd000 (it has $(wc -l < "$work/colors"))"
  elif [ ! -f "$screen" ]; then
    fail "project: your emulator did not write the screen file (the third argument, sprite.screen.bin)"
  elif cmp -s "$screen" "$work/sprite.expected" && [ $status -eq 0 ]; then
    pass "project: sprite draws every pixel of the sprite, 4 x 4 each, and exits with status 0"
  elif ! tr -d '\0' < "$screen" | head -c 1 | grep -q .; then
    fail "project: the screen is all black: sprite did not draw anything"
  elif ! cmp -s "$screen" "$work/sprite.expected"; then
    local b p
    b=$(cmp "$screen" "$work/sprite.expected" | awk '{ print $5 }' | tr -d ,)
    p=$(((b - 1) / 4))
    fail "project: pixel x = $((p % 32)), y = $((p / 32)) is 0x$(pixel "$screen" $p), not 0x$(pixel "$work/sprite.expected" $p)"
  else
    fail "project: sprite drew the right screen but exited with status $status, not 0"
  fi
}

# ------------------------------------------------------------------ main

for group in "$@"; do
  case $group in
    mmio) check_mmio ;;
    sections) check_sections ;;
    startup) check_startup ;;
    project) check_project ;;
    *) echo "check.sh: unknown group $group (mmio, sections, startup, project)"; exit 2 ;;
  esac
done

echo "$passed of $((passed + failed)) checks passed"
[ $failed -eq 0 ]
