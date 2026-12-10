#!/usr/bin/env bash
# tests/check.sh: checks what make built from your build.mk. Run it with
# make test (or make test-lib, test-find, test-lazy, test-whereis); make
# builds "all" first.
#
#   bash tests/check.sh lib find lazy whereis
#
# One group per checkpoint. Each prints PASS lines and stops at its first
# FAIL; the next group still runs. The checks read your files with readelf
# and nm, run your programs, and run gdb on them. They look for words and
# flags, never for addresses, so they work the same on x86-64 and ARM64.

export LC_ALL=C
# Your shell's settings must not help or hurt: the checks run without them.
unset LD_LIBRARY_PATH LD_BIND_NOW LD_PRELOAD

cd "$(dirname "$0")/.." || exit 2
here=$(pwd)
tmp=$(mktemp -d) || exit 2
trap 'rm -rf "$tmp"' EXIT

failed=0
group=
pass() { echo "PASS  $group: $1"; }
fail() { echo "FAIL  $group: $1"; failed=$((failed + 1)); return 1; }

# made FILE CHECKPOINT: FILE exists, or one FAIL line that says what to do.
made() {
    [ -e "$1" ] || fail "$1 was not made: write its rule in build.mk and add it to all (checkpoint $2)"
}

# The value in [...] of one readelf -d tag (SONAME, RUNPATH, RPATH), or nothing.
dtag() { readelf -d "$1" 2>/dev/null | sed -n "s/.*($2) *[^[]*\[\(.*\)\]\$/\1/p" | head -n 1; }
# Every NEEDED name, one per line.
needed() { readelf -d "$1" 2>/dev/null | sed -n 's/.*(NEEDED).*\[\(.*\)\]$/\1/p'; }
# The FLAGS and FLAGS_1 lines of readelf -d.
flags() { readelf -d "$1" 2>/dev/null | grep -E '\((FLAGS|FLAGS_1)\)'; }
# binds_now FILE: the dynamic section asks for binding at load time.
binds_now() { flags "$1" | grep -qE 'BIND_NOW|Flags:.* NOW( |$)'; }

# run PROG...: run a program with a time limit; sets out and status.
run() { out=$(timeout 10 "$@" 2>&1); status=$?; }

want_out=$'hello, world (call 1)\nhello, again (call 2)'

# ---------------------------------------------------------------- checkpoint 1
check_lib() {
    group=lib
    made libgreet.so.1 1 || return
    readelf -h libgreet.so.1 2>/dev/null | grep -q 'DYN (Shared object file)' ||
        fail "libgreet.so.1 is not a shared library (readelf -h does not say \"DYN (Shared object file)\"): link it with -shared" || return
    pass "libgreet.so.1 is a shared library"
    local so
    so=$(dtag libgreet.so.1 SONAME)
    [ -n "$so" ] || fail "libgreet.so.1 has no soname (readelf -d shows no SONAME): add -Wl,-soname,libgreet.so.1" || return
    [ "$so" = libgreet.so.1 ] || fail "the soname is [$so], want [libgreet.so.1]" || return
    pass "soname [libgreet.so.1]"
    local syms
    syms=$(nm -D --defined-only libgreet.so.1 2>/dev/null)
    printf '%s\n' "$syms" | grep -qE ' T greet$' && printf '%s\n' "$syms" | grep -qE ' [BD] greet_count$' ||
        fail "nm -D --defined-only libgreet.so.1 does not list both greet (T) and greet_count (B or D)" || return
    pass "it exports greet and greet_count"
    readelf -rW libgreet.so.1 2>/dev/null | grep -qE 'GLOB_DAT +[0-9a-f]+ +greet_count' ||
        fail "the library does not reach greet_count through its GOT (readelf -r shows no GLOB_DAT for greet_count): compile greet.c with -fPIC for the library" || return
    pass "position-independent: greet_count through the GOT (GLOB_DAT)"
    binds_now libgreet.so.1 &&
        { fail "libgreet.so.1 binds at load time (readelf -d shows BIND_NOW or NOW): leave -z now out of its link"; return; }
    [ -L libgreet.so ] && [ "$(readlink libgreet.so)" = libgreet.so.1 ] ||
        fail "libgreet.so is not a symbolic link to libgreet.so.1 (ln -sf libgreet.so.1 libgreet.so)" || return
    pass "libgreet.so -> libgreet.so.1"
}

# ---------------------------------------------------------------- checkpoint 2
check_find() {
    group=find
    made main-static-lib 2 || return
    run ./main-static-lib
    [ "$out" = "$want_out" ] && [ $status -eq 2 ] ||
        fail "./main-static-lib printed \"$out\" and exited $status; want the two greet lines and exit 2" || return
    needed main-static-lib | grep -q libgreet &&
        { fail "main-static-lib needs a libgreet shared library: link it with libgreet.a"; return; }
    pass "main-static-lib (libgreet.a) prints both lines, exit 2"
    made main-dyn 2 || return
    needed main-dyn | grep -qx libgreet.so.1 ||
        fail "main-dyn does not need libgreet.so.1 (readelf -d: NEEDED $(needed main-dyn | tr '\n' ' ')): link it with -L. -lgreet" || return
    pass "main-dyn: NEEDED [libgreet.so.1]"
    local rp
    rp=$(dtag main-dyn RPATH)
    [ -z "$rp" ] || fail "main-dyn has RPATH [$rp], not RUNPATH: leave out --disable-new-dtags" || return
    rp=$(dtag main-dyn RUNPATH)
    [ -n "$rp" ] || fail "main-dyn has no RUNPATH (readelf -d): add -Wl,-rpath,'\$\$ORIGIN' to its link" || return
    pass "main-dyn: RUNPATH [$rp]"
    run ./main-dyn
    [ "$out" = "$want_out" ] && [ $status -eq 2 ] ||
        fail "./main-dyn printed \"$out\" and exited $status; want the two greet lines and exit 2" || return
    pass "./main-dyn prints both lines, exit 2"
    # Move the whole folder: the program must find the library next to it.
    cp -a . "$tmp/moved" || { fail "could not copy the folder"; return; }
    local found
    found=$(cd / && timeout 10 env LD_TRACE_LOADED_OBJECTS=1 "$tmp/moved/main-dyn" 2>&1 | sed -n 's/^[[:space:]]*libgreet\.so\.1 => \([^ ]*\).*/\1/p')
    [ "$found" = not ] && found=   # ldd says "libgreet.so.1 => not found"
    [ -n "$found" ] && [ "$found" -ef "$tmp/moved/libgreet.so.1" ] ||
        fail "after the folder moved to $tmp/moved, main-dyn found libgreet.so.1 at \"${found:-nowhere}\", not next to itself: is RUNPATH [\$ORIGIN]?" || return
    run sh -c "cd / && '$tmp/moved/main-dyn'"
    [ "$out" = "$want_out" ] && [ $status -eq 2 ] ||
        fail "the moved main-dyn printed \"$out\" and exited $status" || return
    pass "after its folder moves, main-dyn still finds libgreet.so.1 next to itself"
    rm -f "$tmp/moved/libgreet.so.1" "$tmp/moved/libgreet.so"
    run sh -c "cd / && '$tmp/moved/main-dyn'"
    [ $status -eq 127 ] && [[ $out == *'libgreet.so.1: cannot open shared object file'* ]] ||
        fail "with no libgreet.so.1 next to it, the moved main-dyn exited $status, not 127: RUNPATH names a fixed folder ([$rp]); use only \$ORIGIN" || return
    pass "with the library gone, the moved main-dyn stops with exit 127"
}

# ---------------------------------------------------------------- checkpoint 3

# The truth, from gdb: for each answer name, plt, greet or libc.
# slot_word: gdb's "info symbol" for a slot's contents, as one word.
slot_word() {
    case "$1" in
        "greet in section .text of "*libgreet.so.1) echo greet ;;
        *" in section .text of "*libc.so.6) echo libc ;;
        "No symbol matches"*) echo plt ;;
        # Without -fcf-protection there is no .plt.sec, and gdb names the
        # lazy slot's target by the .plt entry itself.
        *"@plt"*|*" in section .plt"*) echo plt ;;
        *) echo "unknown($1)" ;;
    esac
}

# gdb_slots PROG [ENV]: run PROG under gdb; prints "at-main WORD",
# "in-greet WORD" (libgreet's own slot for printf) and "after WORD".
gdb_slots() {
    local libslot
    # libgreet.so.1's PLT slot for printf (at -O1 and above Ubuntu's gcc
    # calls __printf_chk instead).
    libslot=$(readelf -rW libgreet.so.1 | awk '/JUMP_SL/ { sub(/@.*/, "", $5); print $5 }' |
        grep -m 1 -E '^(printf|__printf_chk|puts)$')
    [ -n "$libslot" ] || libslot=printf
    {
        echo 'set debuginfod enabled off'
        echo 'set pagination off'
        [ -n "$2" ] && echo "set environment $2"
        echo 'break main'
        echo 'run'
        echo 'echo @@at-main\n'
        echo "info symbol *(void **)&'greet@got.plt'"
        echo 'break greet'
        echo 'continue'
        echo 'echo @@in-greet\n'
        echo "info symbol *(void **)&'$libslot@got.plt'"
        echo 'finish'
        echo 'echo @@after\n'
        echo "info symbol *(void **)&'greet@got.plt'"
        echo 'delete'
        echo 'continue'
    } > "$tmp/slots.gdb"
    timeout 60 gdb -q -batch -nx -x "$tmp/slots.gdb" "./$1" > "$tmp/gdb.out" 2>&1
    awk '/^@@/ { tag = substr($0, 3); next } tag != "" { print tag "\t" $0; tag = "" }' "$tmp/gdb.out" |
        while IFS=$'\t' read -r tag info; do echo "$tag $(slot_word "$info")"; done
}

# The text after "name =" in answers.txt, lower case, no spaces; a # starts
# a comment, also after an answer.
answer() { sed -n "s/^$1[[:space:]]*=[[:space:]]*//p" answers.txt | head -n 1 | sed 's/#.*//' | tr -d ' \t\r' | tr 'A-Z' 'a-z'; }

check_lazy() {
    group=lazy
    made main-lazy 3 || return
    needed main-lazy | grep -qx libgreet.so.1 ||
        fail "main-lazy does not need libgreet.so.1: link it like main-dyn" || return
    binds_now main-lazy && { fail "main-lazy binds at load time (readelf -d: $(flags main-lazy | sed 's/.*(\(FLAGS[_1]*\)) *//' | tr '\n' ' ')): link it with -Wl,-z,lazy"; return; }
    pass "main-lazy has no BIND_NOW and no NOW flag"
    made main-dyn 2 || return
    binds_now main-dyn ||
        fail "main-dyn should keep Ubuntu's default (BIND_NOW): link it without -z lazy and without -no-pie (with -no-pie, gcc adds no -z now)" || return
    pass "main-dyn keeps BIND_NOW"
    run ./main-lazy
    [ "$out" = "$want_out" ] && [ $status -eq 2 ] ||
        fail "./main-lazy printed \"$out\" and exited $status; want the two greet lines and exit 2" || return
    pass "./main-lazy prints both lines, exit 2"
    [ -f answers.txt ] || fail "answers.txt is missing" || return
    local name
    for name in lazy-before lazy-after bindnow-before dyn-before lib-printf; do
        case "$(answer "$name")" in
            plt|greet|libc) ;;
            '') fail "answers.txt: $name has no answer yet (write plt, greet or libc after the =)"; return ;;
            *) fail "answers.txt: $name = $(answer "$name") is not one of plt, greet, libc"; return ;;
        esac
    done
    gdb_slots main-lazy > "$tmp/lazy.txt"
    gdb_slots main-lazy LD_BIND_NOW=1 > "$tmp/bindnow.txt"
    gdb_slots main-dyn > "$tmp/dyn.txt"
    local truth
    truth="lazy-before $(awk '$1 == "at-main" { print $2 }' "$tmp/lazy.txt")
lazy-after $(awk '$1 == "after" { print $2 }' "$tmp/lazy.txt")
bindnow-before $(awk '$1 == "at-main" { print $2 }' "$tmp/bindnow.txt")
dyn-before $(awk '$1 == "at-main" { print $2 }' "$tmp/dyn.txt")
lib-printf $(awk '$1 == "in-greet" { print $2 }' "$tmp/dyn.txt")"
    local got want
    while read -r name want; do
        case "$want" in
            plt|greet|libc) ;;
            *) fail "gdb could not read the slot for $name (got \"$want\"); its output is in $here/gdb.log"
               cp "$tmp/gdb.out" "$here/gdb.log"; return ;;
        esac
        got=$(answer "$name")
        [ "$got" = "$want" ] || fail "answers.txt: $name = $got, but gdb shows the slot points at: $want" || return
        pass "$name = $got (gdb agrees)"
    done <<< "$truth"
}

# ---------------------------------------------------------------- checkpoint 4
check_whereis() {
    group=whereis
    made whereis 4 || return
    needed whereis | grep -qx libgreet.so.1 ||
        fail "whereis does not need libgreet.so.1: link it like main-dyn" || return
    run ./whereis
    [ $status -eq 0 ] || fail "./whereis exited $status, want 0" || return
    local first rest ino n bad
    first=$(printf '%s\n' "$out" | head -n 1)
    [ "$first" = "hello, whereis (call 1)" ] ||
        fail "the first line of ./whereis is \"$first\", want \"hello, whereis (call 1)\"" || return
    rest=$(printf '%s\n' "$out" | tail -n +2)
    n=$(printf '%s' "$rest" | grep -c '')
    [ "$n" -gt 0 ] || fail "./whereis printed no maps lines after the greeting" || return
    # Each check tests grep's exit status, not an empty capture: an empty
    # line is selected by grep -v, but captures as nothing.
    if printf '%s\n' "$rest" | grep -qx ''; then
        fail "./whereis printed an empty line: fgets keeps each line's newline, so print the line as it is (fputs), with no newline of your own"; return
    fi
    local mapsline='^[0-9a-f]+-[0-9a-f]+ [r-][w-][x-][ps] [0-9a-f]+ [0-9a-f]+:[0-9a-f]+ [0-9]+ +/'
    if printf '%s\n' "$rest" | grep -qv 'libgreet\.so\.1'; then
        bad=$(printf '%s\n' "$rest" | grep -v 'libgreet\.so\.1' | head -n 1)
        fail "./whereis printed a line without libgreet.so.1: \"$bad\""; return
    fi
    if printf '%s\n' "$rest" | grep -qvE "$mapsline"; then
        bad=$(printf '%s\n' "$rest" | grep -vE "$mapsline" | head -n 1)
        fail "this line is not a whole /proc/self/maps line: \"$bad\""; return
    fi
    if [ "$(printf '%s\n' "$rest" | sort | uniq -d | wc -l)" -ne 0 ]; then
        bad=$(printf '%s\n' "$rest" | sort | uniq -d | head -n 1)
        fail "./whereis printed this line twice: \"$bad\""; return
    fi
    printf '%s\n' "$rest" | grep -qE '^[^ ]+ r-xp ' && printf '%s\n' "$rest" | grep -qE '^[^ ]+ rw-p ' ||
        fail "./whereis shows no r-xp (code) line or no rw-p (data) line for libgreet.so.1" || return
    pass "$n lines name libgreet.so.1, with its code (r-xp) and its data (rw-p)"
    ino=$(stat -L -c %i libgreet.so.1)
    if ! printf '%s\n' "$rest" | awk -v i="$ino" '$5 != i { bad = 1 } END { exit bad }'; then
        bad=$(printf '%s\n' "$rest" | awk -v i="$ino" '$5 != i' | head -n 1)
        fail "this line's inode is not libgreet.so.1's ($ino, stat -c %i): \"$bad\""; return
    fi
    pass "every line maps the same file: inode $ino, as stat -c %i says"
}

for g in "$@"; do
    case "$g" in
        lib) check_lib ;;
        find) check_find ;;
        lazy) check_lazy ;;
        whereis) check_whereis ;;
        *) echo "check.sh: unknown group $g"; exit 2 ;;
    esac
done
if [ "$failed" -eq 0 ]; then
    echo "All $# checkpoint(s) pass."
else
    echo "$failed of $# checkpoint(s) fail."
    exit 1
fi
