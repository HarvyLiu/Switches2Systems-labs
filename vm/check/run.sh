#!/bin/sh
# run.sh: the checkpoints of labs/vm. The Makefile calls it:
#   make check-walk-expr  ->  sh check/run.sh walk-expr
#   make check-walk       ->  sh check/run.sh walk   (walk-expr first, then walk)
#   make test             ->  sh check/run.sh all
#   make extra            ->  sh check/run.sh extra
# A checkpoint runs every checkpoint before it first, in order, and stops
# at the first one that fails: each builds on the ones before.
#
#   walk-expr          ./s2walk on Part 37's return, unary and binary
#                      programs; ./s2walk -s on two of them (the visits)
#   walk               ./s2walk on the locals, if, loops and functions
#                      programs and on tests/rv32; ./s2walk -s on five
#   chunk              build/chunk_test (tests/chunk/chunk_test.c with your
#                      chunk.c)
#   disasm             ./s2vm -d on tests/bytecode/NAME.bc: exactly NAME.dis
#   dispatch           ./s2vm -c on the .bc programs that call no function
#                      of their own: the exit status, NAME.out, and
#                      "dispatches: N"; ./s2vm -T: exactly NAME.trace
#   compile-expr       ./s2vm on the return, unary and binary programs
#   compile            ./s2vm on the locals, if and loops programs and on
#                      the tests/rv32 programs that make no call
#   compile-functions  ./s2vm on the functions programs, the tests/rv32
#                      programs that call (call_*.c), and the .bc
#                      programs marked "; run: functions"
#   limits             programs made here (build/limits/): near each limit,
#                      ./s2vm must run them; past it, refuse them
#   extra              tests/extra (s2cc's behavior, not C's): both tools;
#                      never part of make test
#
# A program runs with ASAN_OPTIONS=exitcode=99 UBSAN_OPTIONS=exitcode=99,
# so a sanitizer report shows as status 99 ("a crash?"), and under
# timeout 10 where timeout exists. It must print nothing on stderr (except
# the count that -s or -c asks for). The exit status must be the one
# tests/expected.txt gives (for Part 37's programs, ../compiler's
# tests/expected.txt: what gcc's build gave on the course's emulator); the
# console output must be NAME.out, for the programs that have one.
# The three Part 37 programs with a NAME_client.c are skipped: their main
# is C compiled by gcc for RV32, which neither tool can run.
# Everything goes into build/.

CTESTS=${CTESTS:-../compiler/tests}
T=tests
B=build
DETAILS=3
CHECKPOINTS="walk-expr walk chunk disasm dispatch compile-expr compile compile-functions limits"
export ASAN_OPTIONS=exitcode=99 UBSAN_OPTIONS=exitcode=99

RUN=""
if command -v timeout > /dev/null 2>&1; then RUN="timeout 10"; fi

title() {
    case $1 in
        walk-expr)         echo "s2walk: expressions (tree-walk)" ;;
        walk)              echo "s2walk: variables, if, loops, functions, RV32's rules (tree-walk)" ;;
        chunk)             echo "chunk.c: dynamic arrays (vm-bytecode)" ;;
        disasm)            echo "debug.c: the disassembler (vm-bytecode)" ;;
        dispatch)          echo "vm.c: running hand-written bytecode (vm-dispatch)" ;;
        compile-expr)      echo "compile.c: expressions (vm-project)" ;;
        compile)           echo "compile.c: variables, if, && and ||, loops (vm-project)" ;;
        compile-functions) echo "compile.c and vm.c: functions and calls (vm-project)" ;;
        limits)            echo "compile.c: what the bytecode cannot hold (vm-project)" ;;
        extra)             echo "extra programs: s2cc's behavior, not C's (outside make test)" ;;
        *)                 return 1 ;;
    esac
}

# want KEY: the row of tests/expected.txt (or, for Part 37's programs,
# $CTESTS/expected.txt) for KEY, without the key.
want() {
    case $1 in
        rv32/*|extra/*|bytecode/*|visits/*) f=$T/expected.txt ;;
        *) f=$CTESTS/expected.txt ;;
    esac
    awk -v k="$1" '!/^#/ && $1 == k { $1 = ""; sub(/^ /, ""); print; exit }' "$f"
}

# report FILE: the start of a sanitizer's report.
report() {
    grep -v -i -e 'process memory map' -e '^[[:space:]]*0x[0-9a-fA-F]*-0x' "$1" | head -n 12
}

setup() {
    mkdir -p "$B" || exit 2
    for f in ./s2walk ./s2vm build/chunk_test build/front; do
        if [ ! -x "$f" ]; then
            echo "FAIL  setup: there is no $f: build it first (make)"
            exit 1
        fi
    done
    if [ ! -f "$CTESTS/expected.txt" ]; then
        echo "FAIL  setup: no Part 37 tests in $CTESTS: the checkpoints run its programs (say where they are: make test CTESTS=path)"
        exit 1
    fi
    # Your front end must read every program the checkpoints run: a
    # refusal here is a bug in ../compiler, not in this folder.
    n=0 bad=""
    for f in "$CTESTS"/*/valid/*.c $T/rv32/*.c; do
        case $f in *_client.c) continue ;; esac
        n=$((n + 1))
        $RUN build/front "$f" < /dev/null > "$B/front.out" 2>&1
        s=$?
        if [ $s -ne 0 ] && [ -z "$bad" ]; then bad=$f; why=$(head -n 1 "$B/front.out"); fi
    done
    if [ -n "$bad" ]; then
        echo "FAIL  setup: your front end (lex.c, parse.c and resolve.c in ${COMPILER:-../compiler}) refused $bad, a valid program: finish Part 37 first (make test in ../compiler):"
        echo "  $why"
        exit 1
    fi
}

# run_check TOOL FLAG SRC WANT [OUT]: run TOOL [FLAG] SRC; FLAG -s or -c
# also wants its count line on stderr ("visits: N", "dispatches: N"),
# compared with WANT's second word if there is one. Say what is wrong and
# return 1, or return 0.
run_check() {
    tool=$1 flag=$2 src=$3 status=$4 count=$5 out=$6
    $RUN "$tool" $flag "$src" < /dev/null > "$B/out" 2> "$B/err"
    s=$?
    if [ $s -eq 124 ] && [ -n "$RUN" ]; then
        echo "$tool did not finish within 10 seconds, so it was stopped: does a loop in it never end?"
        return 1
    fi
    if [ $s -eq 99 ]; then
        echo "exit status 99: a crash? AddressSanitizer or UBSan stopped $tool:"
        report "$B/err"
        return 1
    fi
    if [ -n "$flag" ]; then
        what=visits
        [ "$flag" = -c ] && what=dispatches
        grep -v "^$what: [0-9][0-9]*\$" "$B/err" > "$B/err.rest"
        got=$(sed -n "s/^$what: \([0-9][0-9]*\)\$/\1/p" "$B/err")
    else
        cp "$B/err" "$B/err.rest"
    fi
    if [ $s -eq 1 ] && grep -q ': error: ' "$B/err.rest"; then
        echo "$tool refused it (exit status 1):"
        head -n 3 "$B/err.rest"
        return 1
    fi
    if [ -s "$B/err.rest" ]; then
        echo "$tool printed on stderr (exit status $s):"
        head -n 3 "$B/err.rest"
        return 1
    fi
    if [ "$s" != "$status" ]; then
        echo "exit status $s, want $status."
        return 1
    fi
    if [ -n "$out" ] && [ -f "$out" ]; then
        if ! cmp -s "$B/out" "$out"; then
            echo "the console output differs. Got:"
            head -c 200 "$B/out" | od -c | head -n 4
            echo "want:"
            od -c "$out" | head -n 4
            return 1
        fi
    elif [ -s "$B/out" ]; then
        echo "the program printed something; it should print nothing:"
        head -c 200 "$B/out" | od -c | head -n 4
        return 1
    fi
    if [ -n "$flag" ]; then
        if [ -z "$got" ]; then
            echo "no \"$what: N\" line on stderr after $tool $flag."
            return 1
        fi
        if [ -n "$count" ] && [ "$got" != "$count" ]; then
            echo "$what: $got, want $count (README, \"Counting\")."
            return 1
        fi
    fi
    return 0
}

# same_text TOOL FLAG SRC WANTFILE: TOOL FLAG SRC must exit 0, print
# nothing on stderr and print exactly WANTFILE.
same_text() {
    $RUN "$1" $2 "$3" < /dev/null > "$B/out" 2> "$B/err"
    s=$?
    if [ $s -eq 99 ]; then
        echo "exit status 99: a crash? AddressSanitizer or UBSan stopped $1:"
        report "$B/err"
        return 1
    fi
    if [ $s -ne 0 ] && [ "$2" = -d ]; then
        echo "exit status $s, want 0:"
        head -n 3 "$B/err"
        return 1
    fi
    if [ -s "$B/err" ]; then
        echo "$1 printed on stderr (exit status $s):"
        head -n 3 "$B/err"
        return 1
    fi
    if ! cmp -s "$B/out" "$4"; then
        echo "the output differs from $4 (< yours, > want):"
        diff "$B/out" "$4" | head -n 8
        return 1
    fi
    return 0
}

# refused SRC: ./s2vm must refuse it: status 1, "FILE:LINE: error: ".
refused() {
    $RUN ./s2vm "$1" < /dev/null > "$B/out" 2> "$B/err"
    s=$?
    if [ $s -eq 99 ]; then
        echo "exit status 99: a crash? AddressSanitizer or UBSan stopped ./s2vm:"
        report "$B/err"
        return 1
    fi
    if [ $s -ne 1 ]; then
        echo "./s2vm should refuse it (exit status 1, FILE:LINE: error: ...), but it exited $s:"
        head -n 3 "$B/err"
        return 1
    fi
    case $(head -n 1 "$B/err") in
        "$1:"[0-9]*": error: "*) ;;
        *)
            echo "the message should start \"$1:LINE: error: \" (error_at), but it is:"
            head -n 1 "$B/err"
            return 1 ;;
    esac
    if [ -s "$B/out" ]; then
        echo "./s2vm refused it, but it ran something first (it printed on stdout)."
        return 1
    fi
    return 0
}

# --- the programs made for check-limits (build/limits/NAME.c) -----------

# constants N: main returns 1 + 2 + ... + N (N numbers in the pool)
gen_constants() {
    awk -v n="$1" 'BEGIN { printf "int main(void) {\n    return 1"; for (i = 2; i <= n; i++) printf(i % 16 ? " + %d" : "\n        + %d", i); printf ";\n}\n" }'
}
# constants_off N: main sets x = 1 + 2 + ... + N and falls off its end, so
# the implicit return's CONSTANT 0 is certain: N + 1 pool entries
gen_constants_off() {
    awk -v n="$1" 'BEGIN { printf "int main(void) {\n    int x = 1"; for (i = 2; i <= n; i++) printf(i % 16 ? " + %d" : "\n        + %d", i); printf ";\n}\n" }'
}
# slots N: N variables (one, v0 .. v(N-2)), v(k) = k; main returns the last
gen_slots() {
    awk -v n="$1" 'BEGIN { print "int main(void) {\n    int one = 1;\n    int v0 = 0;"; for (i = 1; i <= n - 2; i++) printf "    int v%d = v%d + one;\n", i, i - 1; printf "    return v%d;\n}\n", n - 2 }'
}
# functions N: f1 .. f(N-1) and main; fk(x) = x + k; main returns f(N-1)(0)
gen_functions() {
    awk -v n="$1" 'BEGIN { print "int f1(int x) { return x + 1; }"; for (i = 2; i < n; i++) printf "int f%d(int x) { return f%d(x) + 1; }\n", i, i - 1; printf "int main(void) {\n    return f%d(0);\n}\n", n - 1 }'
}
# the body of a big block: LINES lines of x = y + y + ... (40 times) ...;
big_body() {
    awk -v n="$1" 'BEGIN { for (i = 0; i < n; i++) { printf "        x = y"; for (j = 1; j < 40; j++) printf " + y"; printf ";\n" } }'
}
# if_jump LINES: an if whose body is skipped: main returns 7
gen_if_jump() {
    printf 'int main(void) {\n    int x = 0;\n    int y = 1;\n    int c = 0;\n    if (c) {\n'
    big_body "$1"
    printf '    }\n    return x + 7;\n}\n'
}
# loop_jump LINES: a while whose body runs once: main returns 40
gen_loop_jump() {
    printf 'int main(void) {\n    int x = 0;\n    int y = 1;\n    int c = 1;\n    while (c) {\n        c = 0;\n'
    big_body "$1"
    printf '    }\n    return x;\n}\n'
}

# limit_tests: "NAME STATUS" (STATUS "refused" for a program to refuse).
# constants: 255 or 257 number literals in main (one pool entry each, and
# maybe one more for the implicit return 0), and 256 literals in a main
# that falls off its end (257 entries with the implicit CONSTANT 0: the
# first count past the limit). slots and functions: exactly 256 or 257.
# The jumps: in the shape of the course's compile.c, each line of a big
# block is 122 bytes, so the if skips 530 lines (64,660 bytes) or 540
# (65,880), and the loop jumps back over 530 lines and 13 bytes more
# (64,673) or 540 (65,893). Some leeway is left on purpose: a compile.c
# that makes a few bytes more or fewer gives the same results.
limit_tests() {
    cat << 'EOF'
constants_255 128
constants_256 refused
constants_257 refused
slots_256 254
slots_257 refused
functions_256 255
functions_257 refused
if_jump_64660 7
if_jump_65880 refused
loop_jump_64673 40
loop_jump_65893 refused
EOF
}

make_limit() {
    case $1 in
        constants_255)   gen_constants 255 ;;
        constants_256)   gen_constants_off 256 ;;
        constants_257)   gen_constants 257 ;;
        slots_256)       gen_slots 256 ;;
        slots_257)       gen_slots 257 ;;
        functions_256)   gen_functions 256 ;;
        functions_257)   gen_functions 257 ;;
        if_jump_64660)   gen_if_jump 530 ;;
        if_jump_65880)   gen_if_jump 540 ;;
        loop_jump_64673) gen_loop_jump 530 ;;
        loop_jump_65893) gen_loop_jump 540 ;;
    esac
}

# --- one checkpoint ---------------------------------------------------

# list CHECKPOINT: one test per line, "KIND ARGS"; the kinds are below.
list() {
    case $1 in
        walk-expr|compile-expr)
            tool=./s2walk
            [ "$1" = compile-expr ] && tool=./s2vm
            for f in "$CTESTS"/return/valid/*.c "$CTESTS"/unary/valid/*.c "$CTESTS"/binary/valid/*.c; do
                [ -f "$f" ] && echo "prog $tool $f"
            done
            if [ "$1" = walk-expr ]; then
                echo "visits return/valid/return_2"
                echo "visits binary/valid/precedence"
            fi ;;
        walk|compile|compile-functions)
            case $1 in
                walk)    tool=./s2walk; stages="locals if loops functions" ;;
                compile) tool=./s2vm; stages="locals if loops" ;;
                *)       tool=./s2vm; stages="functions" ;;
            esac
            for st in $stages; do
                for f in "$CTESTS"/$st/valid/*.c; do
                    case $f in *_client.c) continue ;; esac
                    if [ -f "${f%.c}_client.c" ]; then echo "skip $f"; else echo "prog $tool $f"; fi
                done
            done
            for f in $T/rv32/*.c; do
                calls=no
                case $(basename "$f") in call_*) calls=yes ;; esac
                case $1:$calls in
                    walk:*|compile:no|compile-functions:yes) echo "prog $tool $f" ;;
                esac
            done
            if [ "$1" = walk ]; then
                for k in if/valid/short_div loops/valid/while_sum loops/valid/continue_for loops/valid/collatz functions/valid/factorial; do
                    echo "visits $k"
                done
            fi
            if [ "$1" = compile-functions ]; then
                for f in $T/bytecode/*.bc; do
                    grep -q '^; run: functions' "$f" && echo "bc $f"
                done
            fi ;;
        chunk)
            echo "chunk" ;;
        disasm)
            for f in $T/bytecode/*.bc; do echo "dis $f"; done ;;
        dispatch)
            for f in $T/bytecode/*.bc; do
                grep -q '^; run: functions' "$f" || echo "bc $f"
                if [ -f "${f%.bc}.trace" ] && ! grep -q '^; run: functions' "$f"; then echo "trace $f"; fi
            done ;;
        limits)
            limit_tests | while read -r n w; do echo "limit $n $w"; done ;;
        extra)
            for f in $T/extra/*.c; do echo "prog ./s2walk $f"; echo "prog ./s2vm $f"; done ;;
    esac
}

checkpoint() {
    cp=$1
    pass=0 total=0 shown=0
    echo "check-$cp: $(title "$cp")"
    list "$cp" > "$B/list"
    while read -r kind a1 a2 a3; do
        case $kind in
            skip)
                n=${a1#"$CTESTS"/}
                echo "  SKIP  ${n%.c}: its main is in ${n%.c}_client.c, C that gcc compiles for RV32"
                continue ;;
            prog)
                tool=$a1 f=$a2
                case $f in
                    "$CTESTS"/*) key=${f#"$CTESTS"/} ;;
                    *) key=${f#$T/} ;;
                esac
                key=${key%.c}
                label="$key"
                [ "$cp" = extra ] && label="$key ($tool)"
                set -- $(want "$key")
                if [ $# -eq 0 ]; then
                    echo "no row for $key in its expected.txt" > "$B/why"
                    ok=1
                else
                    run_check "$tool" "" "$f" "$1" "" "${f%.c}.out" > "$B/why" 2>&1
                    ok=$?
                fi
                try="$tool $f; echo \$?" ;;
            visits)
                key=$a1
                label="visits: $key"
                set -- $(want "visits/$key")
                run_check ./s2walk -s "$CTESTS/$key.c" "$(want "$key")" "$1" "$CTESTS/$key.out" > "$B/why" 2>&1
                ok=$?
                try="./s2walk -s $CTESTS/$key.c" ;;
            chunk)
                $RUN build/chunk_test < /dev/null > "$B/chunk.out" 2> "$B/chunk.err"
                s=$?
                cat "$B/chunk.out"
                pass=$((pass + $(grep -c '^  PASS  ' "$B/chunk.out")))
                total=$((total + $(grep -c '^  PASS  ' "$B/chunk.out") + $(grep -c '^  FAIL  ' "$B/chunk.out")))
                if [ $s -eq 99 ]; then
                    echo "  FAIL  build/chunk_test stopped with exit status 99: a crash? AddressSanitizer or UBSan stopped it:"
                    report "$B/chunk.err" | sed 's/^/        /'
                    total=$((total + 1))
                elif [ $s -eq 124 ] && [ -n "$RUN" ]; then
                    echo "  FAIL  build/chunk_test did not finish within 10 seconds, so it was stopped"
                    total=$((total + 1))
                elif [ -s "$B/chunk.err" ]; then
                    echo "  FAIL  build/chunk_test printed on stderr (exit status $s):"
                    head -n 3 "$B/chunk.err" | sed 's/^/        /'
                    total=$((total + 1))
                fi
                [ $total -eq 0 ] && total=1
                continue ;;
            dis)
                f=$a1
                label="disassemble ${f#$T/}"
                same_text ./s2vm -d "$f" "${f%.bc}.dis" > "$B/why" 2>&1
                ok=$?
                try="./s2vm -d $f" ;;
            trace)
                f=$a1
                label="trace ${f#$T/}"
                same_text ./s2vm -T "$f" "${f%.bc}.trace" > "$B/why" 2>&1
                ok=$?
                try="./s2vm -T $f" ;;
            bc)
                f=$a1
                key=${f#$T/}
                key=${key%.bc}
                label="run $key.bc"
                set -- $(want "$key")
                run_check ./s2vm -c "$f" "$1" "$2" "${f%.bc}.out" > "$B/why" 2>&1
                ok=$?
                try="./s2vm -c $f" ;;
            limit)
                n=$a1 w=$a2
                mkdir -p "$B/limits"
                make_limit "$n" > "$B/limits/$n.c"
                label="limits/$n"
                if [ "$w" = refused ]; then
                    refused "$B/limits/$n.c" > "$B/why" 2>&1
                else
                    run_check ./s2vm "" "$B/limits/$n.c" "$w" "" "" > "$B/why" 2>&1
                fi
                ok=$?
                try="./s2vm $B/limits/$n.c" ;;
        esac
        total=$((total + 1))
        if [ $ok -eq 0 ]; then
            pass=$((pass + 1))
            echo "  PASS  $label"
        else
            echo "  FAIL  $label"
            if [ $shown -lt $DETAILS ]; then
                sed 's/^/        /' "$B/why"
                echo "        try it: $try"
                shown=$((shown + 1))
            fi
        fi
    done < "$B/list"
    if [ $total -eq 0 ]; then
        echo "  FAIL  check-$cp: no tests were found, so nothing was checked."
        echo "check-$cp: 0 of 0 tests pass."
        return 1
    fi
    if [ $pass -eq $total ]; then
        echo "check-$cp: all $total tests pass."
        return 0
    fi
    echo "check-$cp: $pass of $total tests pass."
    if [ "$cp" != chunk ] && [ $shown -lt $((total - pass)) ]; then echo "(the details are for the first $DETAILS failures only)"; fi
    return 1
}

if [ $# -ne 1 ]; then
    echo "usage: sh check/run.sh all | extra | CHECKPOINT ($CHECKPOINTS)"
    exit 2
fi
if [ "$1" = extra ]; then
    setup
    checkpoint extra
    exit $?
fi
last=$1
[ "$last" = all ] && last=limits
if [ "$1" != all ] && ! title "$1" > /dev/null; then
    echo "run.sh: no checkpoint called $1 ($CHECKPOINTS, or all, or extra)"
    exit 2
fi
setup
for cp in $CHECKPOINTS; do
    if ! checkpoint "$cp"; then
        echo
        echo "Fix check-$cp first ($(title "$cp" | sed 's/.*(\(.*\))$/\1/')): the checkpoints after it build on it."
        exit 1
    fi
    if [ "$cp" = "$last" ]; then
        if [ "$1" = all ]; then echo; echo "All checkpoints pass."; fi
        exit 0
    fi
    echo
done
