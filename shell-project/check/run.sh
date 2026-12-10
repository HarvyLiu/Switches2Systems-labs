#!/bin/bash
# run.sh: the checker for your shell. `make test` runs it.
#
# Each check writes a few command lines to a file and runs
#     timeout 10 ./mysh < commands > out 2> err
# in a fresh, empty folder, then compares what came out. The prompt "mysh> "
# is removed from out first, so a check only sees what the programs printed.
# The Ctrl-C checks start ./mysh in the background with job control on
# (set -m), so it gets its own process group, and then do what Ctrl-C does:
# send SIGINT to that whole group.
#
# Every checkpoint runs, so you see all that is left. The exit status is 0
# only when every check passes.

set -m             # job control: background jobs get their own process group
exec < /dev/null   # nothing here may read the stdin this script came from

SH=${MYSH:-./mysh}
if [ ! -x "$SH" ]; then
    echo "run.sh: build first: make"
    exit 2
fi
SH=$(cd "$(dirname "$SH")" && pwd)/$(basename "$SH")

tmp=$(mktemp -d) || exit 2
trap 'rm -rf "$tmp"' EXIT
trap 'exit 130' INT TERM
mkdir "$tmp/bin" "$tmp/home"
printf '#!/bin/sh\necho hello from greet\n' > "$tmp/bin/greet"
chmod +x "$tmp/bin/greet"

passed=0
failed=0
W=""        # the folder the last run started in
got=""      # its stdout, prompts removed
err=""      # its stderr
rc=0        # its exit status

checkpoint() { echo "-- checkpoint $1"; }
pass() { echo "PASS  $1"; passed=$((passed + 1)); }
fail() {
    echo "FAIL  $1"
    shift
    for line in "$@"; do echo "      $line"; done
    failed=$((failed + 1))
}
show() { # show TEXT: one line, so a FAIL stays short
    if [ -z "$1" ]; then echo "(nothing)"; else printf '%s' "$1" | head -c 200 | tr '\n' '|'; echo; fi
}

# run 'line 1\nline 2' [VAR=value ...]: run the shell on those lines.
run() {
    local input=$1
    shift
    W="$tmp/w"
    rm -rf "$W"
    mkdir "$W"
    printf "$input\n" > "$tmp/in"
    (cd "$W" && env "$@" timeout 10 "$SH" < "$tmp/in" > "$tmp/out" 2> "$tmp/err")
    rc=$?
    got=$(sed 's/mysh> //g' "$tmp/out")
    err=$(cat "$tmp/err")
}

# want_out DESC WANT: stdout (prompts removed) must be exactly WANT.
want_out() {
    if [ "$rc" -eq 124 ]; then
        fail "$1" "the shell was still running after 10 seconds, and timeout stopped it" \
            "${HANG_HINT:-(does it stop at end of file? does it wait for a program that never ends?)}"
    elif [ "$got" == "$2" ]; then
        pass "$1"
    else
        fail "$1" "got:  $(show "$got")" "want: $(show "$2")" \
            "stderr: $(show "$err")"
    fi
}

# want_err DESC TEXT: stderr must contain TEXT.
want_err() {
    if printf '%s' "$err" | grep -qF -- "$2"; then
        pass "$1"
    else
        fail "$1" "stderr: $(show "$err")" "want it to contain: $2"
    fi
}

# ---------------------------------------------------------------- 1
checkpoint "1: run programs"
run '/bin/echo hello world'
want_out "/bin/echo hello world prints hello world" "hello world"
if [ "$rc" -eq 0 ]; then pass "the shell exits with status 0 at end of file"
else fail "the shell exits with status 0 at end of file" "exit status: $rc"; fi
run 'echo   lots    of     spaces'
want_out "extra spaces between words do not count" "lots of spaces"
run 'ls -d /tmp'
want_out "ls is found through PATH" "/tmp"
run 'greet' PATH="$tmp/bin:$PATH"
want_out "a program in a folder added to PATH runs" "hello from greet"
run 'nosuchprog\n/bin/echo after'
want_err "an unknown program prints mysh: nosuchprog: command not found" "mysh: nosuchprog: command not found"
want_out "the shell goes on after an unknown program" "after"
run '\n   \n/bin/echo x'
want_out "empty lines do nothing" "x"
run '/bin/echo before\nexit\n/bin/echo never'
want_out "exit ends the shell" "before"

# ---------------------------------------------------------------- 2
checkpoint "2: cd, a built-in"
run 'cd /tmp\npwd'
want_out "cd /tmp, then pwd prints /tmp" "/tmp"
run 'mkdir sub\ncd sub\npwd'
want_out "cd with a relative path" "$W/sub"
run 'cd /nosuch\npwd'
want_err "cd /nosuch prints mysh: cd: /nosuch: No such file or directory" "mysh: cd: /nosuch: No such file or directory"
want_out "after a failed cd the shell stays where it was" "$W"
run 'cd\npwd' HOME="$tmp/home"
want_out "cd alone goes to \$HOME" "$tmp/home"

# ---------------------------------------------------------------- 3
checkpoint "3: redirect stdout with >"
run 'echo hi > o.txt\ncat o.txt'
want_out "echo hi > o.txt puts hi in o.txt, and not on the screen" "hi"
run 'echo one > o.txt\necho two > o.txt\ncat o.txt'
want_out "> empties the file first" "two"
run 'ls /nosuch > o.txt\ncat o.txt'
want_err "> does not redirect stderr: the error still shows" "nosuch"
if [ -f "$W/o.txt" ] && [ ! -s "$W/o.txt" ]; then pass "> creates the file even when nothing is written"
else fail "> creates the file even when nothing is written" "o.txt is missing, or not empty"; fi

# ---------------------------------------------------------------- 4
checkpoint "4: one pipe"
HANG_HINT="(the shell, and each child, must close the pipe ends it does not use, or the reader never sees end of file)"
want=$(sh -c 'ls / | wc -l')
run 'ls / | wc -l'
want_out "ls / | wc -l prints what sh prints ($want)" "$want"
run 'echo one two three | wc -w'
want_out "echo one two three | wc -w prints 3" "3"
run 'ls -d /tmp | cat > p.txt\ncat p.txt'
want_out "a pipe can end with > FILE" "/tmp"
run 'echo x | cat\n/bin/echo done'
want_out "the shell goes on after a pipe" "$(printf 'x\ndone')"

HANG_HINT=""

# ---------------------------------------------------------------- 5
checkpoint "5: Ctrl-C"
W="$tmp/w"
rm -rf "$W"
mkdir "$W"
printf 'sleep 30\n/bin/echo alive\n' > "$tmp/in"
cd "$W" || exit 2
"$SH" < "$tmp/in" > "$tmp/out" 2> "$tmp/err" &
pid=$!
set +m             # the group is made; no job notices from here on
cd - > /dev/null || exit 2
kid=""
for _ in $(seq 50); do       # wait up to 5 s for sleep 30 to start
    # -x sleep: the child must have reached execvp, so its SIG_DFL is set
    kid=$(pgrep -P "$pid" -x sleep | head -n 1)
    [ -n "$kid" ] && break
    sleep 0.1
done
if [ -z "$kid" ]; then
    kill -KILL -- -"$pid" 2> /dev/null
    wait "$pid" 2> /dev/null
    fail "Ctrl-C ends sleep 30, and the shell goes on" "sleep 30 never started (checkpoint 1 first)"
    fail "a program killed by Ctrl-C makes the shell print [killed by signal 2]" "(not run)"
else
    kill -INT -- -"$pid"     # what Ctrl-C does: SIGINT to the whole group
    for _ in $(seq 50); do   # give the shell up to 5 s to finish
        kill -0 "$pid" 2> /dev/null || break
        sleep 0.1
    done
    kill -KILL -- -"$pid" 2> /dev/null   # anything still running is stuck
    { wait "$pid"; } 2> /dev/null
    rc=$?
    got=$(sed 's/mysh> //g' "$tmp/out")
    err=$(cat "$tmp/err")
    if [ "$rc" -eq 0 ] && printf '%s\n' "$got" | grep -qx alive; then
        pass "Ctrl-C ends sleep 30, and the shell goes on"
    elif [ "$rc" -eq 137 ]; then
        fail "Ctrl-C ends sleep 30, and the shell goes on" \
            "5 seconds after Ctrl-C the shell had still not finished, so sleep 30 kept running" \
            "(does the child set SIGINT back to SIG_DFL before execvp?)" \
            "stderr: $(show "$err")"
    elif [ "$rc" -eq 130 ]; then
        fail "Ctrl-C ends sleep 30, and the shell goes on" \
            "the shell itself was killed by SIGINT (exit status 130)" \
            "(the shell must ignore or catch SIGINT)" \
            "stderr: $(show "$err")"
    else
        fail "Ctrl-C ends sleep 30, and the shell goes on" \
            "exit status $rc, stdout: $(show "$got")" "want: alive, and exit status 0" \
            "stderr: $(show "$err")"
    fi
    if printf '%s\n' "$got" | grep -qxF '[killed by signal 2]'; then
        pass "a program killed by Ctrl-C makes the shell print [killed by signal 2]"
    else
        fail "a program killed by Ctrl-C makes the shell print [killed by signal 2]" \
            "stdout: $(show "$got")" "(after waitpid: WIFSIGNALED and WTERMSIG)" \
            "stderr: $(show "$err")"
    fi
fi

echo
if [ "$failed" -eq 0 ]; then
    echo "All tests passed."
    exit 0
fi
echo "$failed of $((passed + failed)) checks failed."
exit 1
