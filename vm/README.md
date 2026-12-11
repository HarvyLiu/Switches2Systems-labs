# Part 38: s2walk and s2vm, a tree-walker and a bytecode VM

In this folder you run the C programs of Part 37 without compiling them to
RV32. You write two interpreters for s2cc's language, both built on the
front end you wrote in Part 37 (lex, parse, resolve):

- `s2walk` walks the tree: it evaluates each node by visiting its
  children (tree-walk).
- `s2vm` compiles the tree to bytecode, a list of one-byte instructions
  for a stack machine, then runs that bytecode in a loop: fetch, decode,
  execute, as your emulator does for RV32 (vm-bytecode, vm-dispatch,
  vm-project).

Both must give the same exit status and output as s2cc's code on your
emulator. You build them over the four chapters of Part 38, one or more
checkpoints per chapter.

## First: your Part 37 front end

`s2walk` and `s2vm` are compiled from `cc.h`, `util.h`, `util.c`,
`lex.c`, `parse.c` and `resolve.c` in `../compiler`, your Part 37 folder.
Nothing is copied: when you fix your front end there, both tools get the
fix. If your compiler is somewhere else, say where its `s2cc` is:

```
make test S2CC=path/to/compiler/s2cc
```

or put `S2CC = path/to/compiler/s2cc` in a file called `config.mk` next
to this Makefile. Until the front end is there, `make` says what is
missing and every test target prints `FAIL  setup: ...`. The tests also
run every program through your front end first; if it refuses one, they
print `FAIL  setup: your front end ... refused ...`: finish Part 37's
`make test` first.

## Build and run

```
make                        # builds ./s2walk and ./s2vm
./s2walk prog.c; echo $?    # run prog.c by walking its tree
./s2walk -s prog.c          # the same, then "visits: N" on stderr
./s2vm prog.c; echo $?      # compile prog.c to bytecode and run it
./s2vm -d prog.c            # print the bytecode (disassemble), do not run
./s2vm -T prog.c            # run it, printing the stack and each instruction
./s2vm -c prog.c            # run it, then "dispatches: N" on stderr
./s2vm tests/bytecode/hello.bc   # bytecode written by hand (below)
make check-walk-expr        # checkpoint 1; the others are below
grep -n "TODO walk" *.c *.h # one checkpoint's work
```

The exit status is the low 8 bits of what `main` returns, as on your
emulator. Both tools stop with exit status 1 and one line on stderr,
`FILE:LINE: error: MESSAGE`, for a program they cannot take (a front-end
error, or something the bytecode cannot hold); with 2 for a wrong command
line; with 3 when a run cannot go on (no `main`, a call to a function
that is declared but never defined, or more calls in progress than the
tool allows). For the call with no definition, the course's s2walk
prints `s2walk: FILE:LINE: 'f' has no definition to run` (`f` being the
function's name) when the call runs. Both are always built with
AddressSanitizer and UBSan: a bug that reads outside an array, or C's
undefined behavior such as a signed overflow, stops them with a report
instead of a wrong answer. A walker calls itself in C for every call in
the program, so a very deep recursion can also use up the C stack:
AddressSanitizer then stops it with a stack-overflow report.

## The files

| File | Who writes it | What it is |
|---|---|---|
| `rv32.h` | you (tree-walk) | `+ - *`, negation, `/` and `%` with your emulator's rules |
| `walk.c` | you (tree-walk) | `walk`: `eval` for expressions, `exec` for statements |
| `chunk.c` | you (vm-bytecode) | a chunk: the code bytes, a line for each byte, the constant pool |
| `debug.c` | you (vm-bytecode) | the disassembler (`s2vm -d`, and each line of `-T`) |
| `vm.c` | you (vm-dispatch) | `vm_run`: the dispatch loop |
| `compile.c` | you (vm-project) | the tree -> bytecode |
| `vm.h` | given | the opcodes, `Chunk`, `Function`, `Program`, every prototype |
| `program.c` | given | the opcode names, the function table, the natives (`putchar`, `sp_aligned`) |
| `bcload.c` | given | reads a `.bc` file (bytecode written by hand) into a `Program` |
| `walk_main.c`, `vm_main.c` | given | the two command lines; `vm_main.c` also prints `-T`'s stack lines |
| `check/` | given | the tests (`run.sh`), `make compare` (`compare.sh`), a front-end probe |
| `tests/` | given | the tests below |

Each of your files compiles from the start: its functions stop with
`TODO CHECKPOINT: ... is not written yet` (exit status 4) until you write
them. The comment at the top of each file says what to write for which
checkpoint.

## How the tests work

Most tests are Part 37's programs: the `valid/` programs in
`../compiler/tests` (or `CTESTS=path`), with Part 37's expected exit
status and output. So s2walk and s2vm must give what gcc's build of each
program gives on the course's emulator, the same answers your s2cc's code
had to give. The three programs with a `NAME_client.c` are skipped (a
`SKIP` line): their `main` is in the client, C that gcc compiles for
RV32, and neither of your tools can run gcc's RV32 code.

`tests/rv32/` holds programs whose result C does not fix: division by
zero, `INT_MIN / -1`, a signed overflow, which operand of `+` runs first.
Their expected results (`tests/expected.txt`) are what the course's s2cc
gives on the course's emulator, not what gcc gives: your tools must
follow s2cc and your RV32 machine, not the host's C. The rules are the
ones your emulator's `exec.c` already has (emu-alu, emu-memory); write
them again in `rv32.h`, and use `rv32.h` in both tools.
It also holds a few programs for what Part 37's tests never try:
`&&` and `||` returned as values, the order of a call's arguments, and
a `return` from inside loops (`return_loop.c`).

Each test runs under `timeout 10`, with `ASAN_OPTIONS=exitcode=99` and
`UBSAN_OPTIONS=exitcode=99`, so a sanitizer report shows as `exit status
99: a crash?` with the start of the report. A tool must print nothing on
stderr except the count that `-s` or `-c` asks for.

## The checkpoints

Each `make check-X` runs the checkpoints before it first and stops at
the first that fails; `make test` runs them all.

| Checkpoint | Chapter | What it runs |
|---|---|---|
| `check-walk-expr` | tree-walk | `./s2walk` on Part 37's `return`, `unary` and `binary` programs; the visits of two |
| `check-walk` | tree-walk | `./s2walk` on the `locals`, `if`, `loops` and `functions` programs and `tests/rv32`; the visits of five |
| `check-chunk` | vm-bytecode | `tests/chunk/chunk_test.c` on your `chunk.c`: 100,000 bytes, 300 constants, under ASan |
| `check-disasm` | vm-bytecode | `./s2vm -d` on each `tests/bytecode/NAME.bc`: exactly `NAME.dis` |
| `check-dispatch` | vm-dispatch | `./s2vm -c` on the `.bc` programs: the exit status, `NAME.out` and the dispatches; `./s2vm -T` on three: exactly `NAME.trace` |
| `check-compile-expr` | vm-project | `./s2vm` on the `return`, `unary` and `binary` programs |
| `check-compile` | vm-project | `./s2vm` on the `locals`, `if` and `loops` programs and the `tests/rv32` programs with no call |
| `check-compile-functions` | vm-project | `./s2vm` on the `functions` programs, `tests/rv32/call_*.c`, and the `.bc` programs marked `; run: functions` |
| `check-limits` | vm-project | programs made on the spot near each limit of the bytecode: `./s2vm` must run those just inside and refuse those just past it |

`make extra` runs both tools on `tests/extra/`: s2cc's behavior, not
C's (a variable read before it is given a value; a function that falls
off its end). C leaves both undefined; s2cc's code gives a definite
answer, and so should your tools. It is not part of `make test`.

## Counting

`-s` and `-c` count the work each tool does, and the tests compare some
counts exactly, so both follow one rule:

- **s2walk:** every call of `eval` or `exec` adds 1 to `walk_visits`,
  once per node it visits (a function's body block and its `return`
  count too). `return 1 - 2;` in a `main` is 5 visits. Each time the
  run reaches a node is one call and one visit (a loop's condition is
  visited on every round), and nothing else is: `run_function` and a
  native are not visits, a parameter's `ND_DECL` is never visited, `=`
  evaluates only its right side, and the side of `&&` or `||` that does
  not run is not visited. The count goes on over every call of the
  program's functions; `walk_main.c` prints it once, after `main` has
  returned.
- **s2vm:** every instruction the loop fetches adds 1 to
  `vm_dispatches`, before its `switch`. Operand bytes are not
  instructions. A native call (`putchar`) is one dispatch, its `CALL`.

## The output formats

`./s2walk -s` and `./s2vm -c` print one line on stderr after the run:
`visits: N` and `dispatches: N`. The given drivers print these; you only
count.

`./s2vm -d` prints each function with code: a header, then one line per
instruction. Here is `tests/bytecode/locals.dis`:

```
main: parameters 0, slots 2, bytes 16, constants 3
   0  line 5    CONSTANT        0  ; 3
   2  line 6    SET_LOCAL       1
   4  line 7    POP
   5  line 8    CONSTANT        1  ; 10
   7  line 9    CONSTANT        2  ; 5
   9  line 10   SET_LOCAL       0
  11  line 11   ADD
  12  line 12   GET_LOCAL       1
  14  line 13   MUL
  15  line 14   RETURN
```

The header is `NAME: parameters A, slots S, bytes B, constants K`. An
instruction line is the offset (`%4d`), two spaces, `line N` (padded to 8
characters) where the line differs from the byte before (and at offset
0), else 8 spaces, two spaces, then the instruction. An instruction
with no operand is its name alone, with nothing after it (`POP`). One
with an operand is its name padded to 13 characters (`%-13s`), a space
and the operand (`%3d`); `CONSTANT` adds `  ; VALUE`, `CALL` adds
`  ; NAME`, and the three jumps add `  ; to OFFSET`, the offset they go
to. Every line ends with a newline, with no space before it. The `.dis`
files in `tests/bytecode` show every kind.

`./s2vm -T` prints, before each instruction it runs, the stack (10
spaces, then the values in brackets from the bottom up, `[0 3 10]`), then
the instruction as `-d` prints it; and a line `-- NAME --` first, and
again whenever the function or the number of calls in progress changes
(a call, a return). The program's own
output comes out among these lines, where it happens. `vm_main.c` prints
the stack and calls your `disassemble_instruction`; your `vm_run` calls
`vm_trace` (`vm.h`) at the top of its loop when `trace` is not 0.

## Bytecode by hand: `.bc` files

`bcload.c` reads a text form of bytecode, so `check-disasm` and
`check-dispatch` can test the disassembler and the VM before
`compile.c` exists:

```
; hello.bc: a comment runs from ; to the end of the line.
; status: 5
function main 0 0       ; function NAME ARITY SLOTS
        CONSTANT 5      ; CONSTANT takes the value; bcload adds it to the pool
        CONSTANT 72
        CALL putchar    ; CALL takes a function's name, or a native's
        POP
        RETURN
```

The instruction names are `vm.h`'s, without `OP_`. `GET_LOCAL` and
`SET_LOCAL` take a slot number. `JUMP` and `JUMP_IF_FALSE` take a label
further down, `LOOP` a label further up; a label is `NAME:` on its own
line. A line may hold several instructions (`CONSTANT 2  CONSTANT 3
ADD`). Each byte's line is its line in the `.bc` file, so the
instructions of one line share it (`compare.bc`). A function must end
with `RETURN`, `JUMP` or `LOOP`. `; status: N` is the exit status the
test wants; `; run: functions` marks a program that calls a function of
its own (`check-compile-functions` runs it, once your VM has frames).

## Chapter by chapter

### tree-walk (`check-walk-expr`, `check-walk`)

Write `rv32.h` first, from your emulator's rules, then `walk.c`.
`check-walk-expr` needs numbers, `- ~ !`, the binary operators, a block
and `return`. `check-walk` needs everything else: variables (each
function call gets its own array of slots, numbered by resolve),
`&&` and `||` (0 or 1, and the right side only when it is needed), `if`,
the loops with `break` and `continue`, and calls, including to
`putchar` and `sp_aligned` (natives: `program.c`'s `find_native` gives
the C function for each; `sp_aligned` answers 1, since the walker has no
RV32 stack pointer). The operands of a binary operator run left first,
then right, as in s2cc's code (`tests/rv32/assign_order.c`), and so do
a call's arguments (`tests/rv32/call_args_order.c`).

`walk.c` has three functions. `eval` returns an expression's value.
`exec` runs a statement and returns how it ended, a `Flow`: `NORMAL`,
or `BROKE`, `CONTINUED` or `RETURNED` on their way out of the blocks
around them. A block stops at the first statement that does not end
`NORMAL`; the nearest loop takes `BROKE` and `CONTINUED`;
`run_function` takes `RETURNED` (the value is in the frame). A function
that ends without `return` gives 0, `main` too, as s2cc's code does.
The comments in `walk.c` say what each node kind needs.

`make check-walk` also runs `check-walk-expr` first. Its `SKIP` lines
are the three Part 37 programs whose `main` is in a client (above); they
count neither as passing nor as failing.

### vm-bytecode (`check-chunk`, `check-disasm`)

`chunk.c`: three growing arrays (the code, a line for each byte, the
constants), each grown when full, as in Part 14's vector-project. In
`vm.h`'s `Chunk`, `code` and `lines` share one `count` and one
`capacity` (each byte has its line, so they grow together); the pool
has its own in `constants`. `init_chunk` sets every count and capacity
to 0 and every pointer to `NULL`, whatever the struct held before;
`free_chunk` frees the three arrays and leaves the chunk as `init_chunk`
does. `add_constant` adds a new entry on every call, even for a value
the pool already has, and returns its index (0 for the first).

`check-chunk` runs `tests/chunk/chunk_test.c` (read it), which calls
your four functions directly: on a chunk full of garbage, `init_chunk`;
100,000 `write_chunk` calls, each byte and line read back; at most 40
changes of `capacity` in those writes (growing by a fixed step is too
slow: double it); 300 `add_constant` calls, each returning its call's
number, at most 20 changes of the pool's capacity, and the code left
alone; `free_chunk`; and the chunk used again after it. It runs under
AddressSanitizer, so a write past an array's end, or a use of the old
pointer after `realloc` has moved the array, stops it with a report;
and at exit, LeakSanitizer reports an array that `free_chunk` did not
free. The driver's `PASS` lines before such a stop are still printed.

`debug.c`: the formats above, for any function `s2vm -d` gives it
(`vm_main.c` calls `disassemble_function` for each function with code).
The header's numbers are the function's `arity`, `slots`, its chunk's
`count` and its pool's `count`. The operand sizes are `vm.h`'s: one
byte for `CONSTANT`, `GET_LOCAL`, `SET_LOCAL` and `CALL`, none for the
others, and two for the jumps. `CONSTANT`'s value is the pool entry its
operand names; `CALL`'s name is the function its operand names in the
program's table (`p->items`). A jump's operand is a distance: its two
bytes read as one number, high byte first, counted from the byte after
the operand, forward for `JUMP` and `JUMP_IF_FALSE` and backward for
`LOOP` (`tests/bytecode/wide_jumps.bc` jumps more than 255 bytes both
ways, so both bytes count). Its line shows that distance as the operand
and the offset it leads to after `; to`. `disassemble_instruction`
returns the offset of the next instruction.

### vm-dispatch (`check-dispatch`)

`vm.c`: the dispatch loop for every opcode except a `CALL` into one of
the program's own functions (that comes in vm-project). The arguments of
a binary operator are on the stack with the left one pushed first.
`SET_LOCAL` leaves its value on the stack: an assignment is an
expression. `JUMP_IF_FALSE` always pops its value. The jump distance is
the two operand bytes, high byte first, counted from the byte after
them.

### vm-project (`check-compile-expr`, `check-compile`, `check-compile-functions`, `check-limits`)

`compile.c`, in the shape of your `gen.c`, then frames in `vm.c`: a
`CALL` to a function with code starts a new frame whose slots begin at
its first argument on the stack; `RETURN` takes the frame's slots and
temporaries away and leaves the result. The limits are the operand
sizes: one byte for a constant's index, a slot and a function's index;
two bytes for a jump.

## make compare

```
make compare F=prog.c       # one program, four ways
make compare                # every program in tests/bench
```

It runs the program with `./s2walk -s`, with `./s2vm -c`, and as RV32
code on your emulator twice: compiled by your s2cc and by
riscv64-unknown-elf-gcc -O0 (each linked like Part 37's tests). Every leg
must give the same exit status and output, and it prints each one's
count. For the RV32 legs your emulator needs one more option: add `-c` to
`../emu/main.c`, so that after a run it prints `steps: N` on stderr, N
being the steps the program ran. Say where your emulator is with
`EMU=path` (default `../emu/emu`) and your compiler with `S2CC=path`.
The counts compare only within one kind: a visit, a dispatch and an RV32
step are different amounts of work.

## What the tools do not do

They take exactly the C that s2cc takes, and no more. They do not check
that the program's behavior is defined in C: they do what s2cc's code
does. `walk_main.c` and `vm_main.c` keep the low 8 bits of `main`'s
result, as the exit device does; Linux keeps only the low 8 bits of an
exit status too, so no test could tell if they did not.
