# Part 37: s2cc, a compiler from a small C to RV32 assembly

In this folder you write a compiler: a C program, `s2cc`, that reads a
program in a small part of C and writes RV32 assembly for it. GNU as and ld
(the course's cross-compiler) turn that assembly into the two image files
of Part 17, and your own emulator runs them. You build it over the seven
chapters of Part 37, one checkpoint per chapter, always in the same files:
each chapter adds to what the one before it wrote.

## First: two files from Part 17

The tests link every compiled program with your own startup code. Copy it
from your Part 17 folder:

```
cp ../bare-metal/start.s ../bare-metal/link.ld .
```

Until both are here, every test target prints `FAIL  setup: copy start.s
and link.ld ...` and stops.

## Build and run

```
make                       # builds ./s2cc
./s2cc prog.c -o prog.s    # compile
./s2cc -t prog.c           # print the tokens, one per line
./s2cc -a prog.c           # print the tree (after resolve), one node per line
make check-return          # checkpoint 1; the others are below
make run F=prog.c          # compile, link and run prog.c on your emulator
grep -n "TODO return" *.c  # one chapter's work
```

`./s2cc` exits with status 0 when it worked, 1 for an error in the C
source, and 2 when a file cannot be read or written or the command line is
wrong. An error in the source prints one line on stderr,
`FILE:LINE: error: MESSAGE`, and leaves no `.s` file. `./s2cc` is always
built with AddressSanitizer and UBSan.

Your emulator: the tests run `$(EMU) -n 1000000 NAME.text.bin
NAME.data.bin`, with `EMU = ../emu/emu` unless you say otherwise (`make test
EMU=path`, or a line `EMU = path` in a file `config.mk` next to the
Makefile). The Part 17 emulator is all it needs.

## The files

| File | What is in it | Yours? |
|---|---|---|
| `cc.h` | `Token` (a linked list) and `Node` (one struct for every kind of tree node), with every kind listed under the chapter that adds it; the four passes' functions | read it; change it only to add a field you want |
| `main.c` | The command line; reads the file, removes an older output of the same name, and calls `lex`, `parse`, `resolve`, `gen`; opens the output only after all three checks passed; `-t` and `-a` | given |
| `util.c`, `util.h` | `error_at` (prints `FILE:LINE: error: ...`, removes a half-written output, exits 1), `xcalloc`, `read_file`, `open_output`, and `__asan_default_options`, which turns off leak reports (s2cc never frees its tokens and tree, because the operating system takes the memory back when it exits) and stops s2cc with status 99 once it uses 1 GB, so a lexer loop that keeps making tokens cannot fill the machine's memory | given |
| `lex.c` | The lexer: text to tokens | yours |
| `parse.c` | The parser: tokens to a tree (four small helpers are given) | yours |
| `resolve.c` | From compiler-locals on: names to stack slots, and the errors the parser cannot see | yours |
| `gen.c` | The code generator: the tree to assembly (`emit` is given) | yours |
| `tests/` | The test programs, `tests/expected.txt` and `tests/rt/` (below). Do not edit them. | |
| `check/run.sh` | The checker that `make check-...` runs | given |

Every `TODO` names its checkpoint: `TODO return`, `TODO unary`,
`TODO binary`, `TODO locals`, `TODO if`, `TODO loops`, `TODO functions`.

## How the tests work

`tests/STAGE/` holds one checkpoint's programs (`STAGE` is `return`,
`unary`, `binary`, `locals`, `if`, `loops` or `functions`):

- **`valid/NAME.c`**: `./s2cc` must exit 0 and write `NAME.s`. The checker
  then assembles and links it with `riscv64-unknown-elf-gcc -march=rv32im
  -mabi=ilp32 -nostdlib -T link.ld` (as the assembler and linker only),
  together with your `start.s`, the course's `tests/rt/check.s` (`int
  sp_aligned(void)`: 1 if sp is a multiple of 16 when it is called) and
  `tests/rt/lib.c` (`int putchar(int c)`, which prints on the console), and
  `NAME_client.c` if there is one (C compiled by gcc -O0 that calls your
  code, or that your code calls). Part 17's two `objcopy` lines make the
  image files; your emulator runs them. The exit status, and the console
  output for programs that print (`NAME.out`), must be what gcc's own build
  of the same program gave on the course's emulator (`tests/expected.txt`).
  The emulator must print nothing on stderr: a fault, or a program still
  running after 1,000,000 steps, fails even if the status matches.
- **`invalid/NAME.c`**: `./s2cc` must exit with status 1, print a message
  that starts `FILE:LINE: error: ` (with `FILE` as given on the command
  line), and leave no `NAME.s`. Where `tests/expected.txt` says `line N`,
  the message must name line N. The wording is yours. These count only once
  `./s2cc` compiles `tests/return/valid/return_2.c`: a compiler that refuses
  everything would pass them for the wrong reason.
- **`unsupported/NAME.c`**: valid C that s2cc refuses on purpose (a number
  too big for an `int`, nine parameters, `int f()`, `&`): the same rules as
  `invalid/`.
- **`extra/NAME.c`**: programs beyond the chapters (`do ... while`, `?:`),
  for when you want to go further. `make extra` runs them like `valid/`;
  `make test` never does.

`./s2cc` runs with `ASAN_OPTIONS=exitcode=99 UBSAN_OPTIONS=exitcode=99`, so
a sanitizer report shows as status 99 ("crashed") and never passes for a
refusal. It also runs under `timeout 10`: a loop that never moves past a
character stops with a message instead of hanging the checker. From
check-binary on, every `addi sp, sp, N` in a valid program's `.s` must have
N a multiple of 16. The checker works in `build/STAGE/`,
where you find each `NAME.s`, `NAME.elf` and the image files.

`make run F=prog.c` does the same for one program of yours and prints its
exit status; `make gcc F=prog.c` builds it with gcc -O0 instead (its
assembly goes to `build/gcc/prog.s`), to compare.

The Makefile takes the Windows folders (`/mnt/c/...`) that WSL2 adds out of
`PATH` for the commands it runs, because gcc looks for its helper programs
in each of them on every link, which makes the checks about 7 times slower
(1.9 s against 0.27 s for check-return). A toolchain you installed under
`/mnt` yourself is dropped too; the course's install puts it in `/usr/bin`.

## The checkpoints

| Command | Chapter | What you write | What it checks |
|---|---|---|---|
| `make check-return` | A Compiler for One Number | the lexer for the first tokens, the parser for `int main(void) { return N; }`, its code | `tests/return`: spaces, comments, numbers; 16 programs to refuse |
| `make check-unary` | Unary Operators | `- ~ !` and parentheses | `tests/unary` |
| `make check-binary` | Binary and Relational Operators | `+ - * / %` and `< <= > >= == !=`, precedence and grouping, stack temporaries | `tests/binary`, and sp moved in steps of 16 |
| `make check-locals` | Local Variables | `int` variables, `=`, the frame, `resolve.c` | `tests/locals` |
| `make check-if` | if and Blocks | `if`/`else`, `{ }` blocks with their own names, `&&` and `\|\|` | `tests/if` |
| `make check-loops` | Loops | `while`, `for`, `break`, `continue` | `tests/loops` |
| `make check-functions` | Functions: Following the Convention | several functions, parameters, calls, declarations | `tests/functions`, with gcc-compiled callers and callees |
| `make test` | | everything | every checkpoint in order; it stops at the first that fails |

A checkpoint prints `PASS` or `FAIL` for each test, and for the first three
failures it says what went wrong and the command to try it yourself. Keep
running `make test`, not only the new checkpoint: a change for a later
chapter can break an earlier one.

## The output

Any assembly GNU as accepts will do, but the course's compiler, and every
listing in the chapters, prints it this way: a directive or instruction
after 4 spaces, one space between an instruction and its operands and after
each comma, a label at the start of its line, a newline at the end of every
line. The file starts with `.text`; each function is `.globl NAME`, then
`NAME:`.

## Chapter by chapter

### compiler-1: one number (`check-return`)

**Tokens.** Skip spaces, tabs, `\r`, newlines (count the lines from 1) and
C's rarer `\f` and `\v`, `//` comments to the end of the line (or to the end of the file: the last
line may have no newline), and `/* ... */` comments (count the newlines inside them; a comment
that never ends is an error, reported on the line where it starts). A
**number** is one or more digits; its value goes in `value` (`int64_t`), its
digits in `text`. A number has no sign: `-5` is two tokens, `-` and `5`
(compiler-unary adds `-`). Every number is decimal, leading zeros too:
s2cc reads `010` as ten (C reads it as octal 8; no test writes one), and
any number of leading zeros is fine: `text`, a `char[64]`, keeps only
the first 63 digits (cut the rest off, it is not an error; `value` is what
counts). A
letter or `_` right after the digits (`1x`) is an error, and so is a value
above 2147483647 (s2cc's numbers are `int`): check that after each digit
you add, so that even a number of 30 digits never overflows `value`. A **name** is
a letter or `_`, then letters, digits and `_`: read the whole word, then
compare it with the keywords (`int`, `void`, `return`), so `return2` is one
name. A name of 63 characters is fine and one of 64 or more is an error
(`text` is a `char[64]`). **Punctuation**:
`( ) { } ;`. Any other character is an error ("unexpected character"). The
list ends with a `TK_EOF` token whose text is `end of file`. A NUL byte
(`'\0'`) in the file ends the text early: `read_file` returns a C
string, so the lexer never sees what comes after it. Use
`c >= '0' && c <= '9'` and the like, not `<ctype.h>`.

`int main(void) { return 2; }` is 10 tokens and the end:

```
  1  keyword  int
  1  name     main
  1  punct    (
  1  keyword  void
  ...
  1  punct    }
  1  end
```

**Grammar.** One rule:

```
program = "int" "main" "(" "void" ")" "{" "return" NUMBER ";" "}" END
```

Any other token where one of these should be is an error on that token's
line, such as `expected ';' before '}'`; so are a name other than `main`
(until compiler-functions; on the line of that name) and any token after the `}`. The tree: an `ND_FUNC` named
`main` whose `body` is an `ND_RETURN` whose `lhs` is an `ND_NUM`; each node
carries the line of the token it starts with (`-a` prints it), so an
`ND_DECL` (compiler-locals) carries the line of its `int`. From
compiler-binary on, an operator's node with two operands (`ND_ADD` and the
rest) carries the line of its operator instead, and so does `ND_ASSIGN`
(compiler-locals): the line of its `=`.

**Code.** No frame yet:

```
    .text
    .globl main
main:
    li a0, 2
    ret
```

`start.s` calls `main` and stores `a0` to the exit device, so the program's
exit status is the low 8 bits of the number (`return 256;` exits 0).

### compiler-unary: `- ~ !` (`check-unary`)

**Tokens:** `-`, `~`, `!`, and `--` as one token that no rule uses: then
`--2` is refused (C reads it as a decrement), while `- -2` is 2.

**Grammar:** the number becomes an expression:

```
unary   = ("-" | "~" | "!") unary | primary
primary = NUMBER | "(" expr ")"
expr    = unary                   (for now)
```

**Tree and code**, post-order: the operand's code, then one instruction on
`a0`: `ND_NEG` `neg a0, a0`, `ND_BITNOT` `not a0, a0`, `ND_NOT` `seqz a0,
a0`. `-~!0` is `li a0, 0`, `seqz`, `not`, `neg`: 2.

### compiler-binary: `+ - * / %` and comparisons (`check-binary`)

**Tokens:** `+ * / % < >`, the two-character `<= >= == !=` (try them before
the one-character ones), and `++` as a token no rule uses, like `--`.

**Grammar:** one function per precedence level, lowest first; `{ ... }`
means "zero or more times". Each level is a loop that builds the tree to
the left, so `10 - 3 - 2` is `(10 - 3) - 2` = 5 and `3 > 2 > 1` is 0.

```
expr       = equality
equality   = relational { ("==" | "!=") relational }
relational = additive { ("<" | "<=" | ">" | ">=") additive }
additive   = term { ("+" | "-") term }
term       = unary { ("*" | "/" | "%") unary }
```

**Code.** The left side's code, a push, the right side's code, a pop into
`t0`, one or two instructions. A push and a pop take 16 bytes, so `sp`
stays a multiple of 16 (the calling convention's rule), and the checker
fails any `addi sp, sp, N` whose N is not a multiple of 16:

```
    <left>              # value in a0
    addi sp, sp, -16    # push
    sw a0, 0(sp)
    <right>             # value in a0
    lw t0, 0(sp)        # pop: left in t0
    addi sp, sp, 16
    add a0, t0, a0
```

| Node | Instructions (left in `t0`, right in `a0`) |
|---|---|
| `+ - * / %` | `add` / `sub` / `mul` / `div` / `rem a0, t0, a0` |
| `<` | `slt a0, t0, a0` |
| `>` | `slt a0, a0, t0` |
| `<=` | `slt a0, a0, t0` then `xori a0, a0, 1` |
| `>=` | `slt a0, t0, a0` then `xori a0, a0, 1` |
| `==` / `!=` | `sub a0, t0, a0` then `seqz a0, a0` / `snez a0, a0` |

RV32's `div` and `rem` round toward zero as C does (`-7 / 2` is -3, `-7 %
2` is -1); dividing by zero does not trap (the tests never do it).

### compiler-locals: variables and the frame (`check-locals`)

**Tokens:** `=`.

**Grammar:** the body becomes a list of items; assignment is the lowest
level and groups from the right (`a = b = 3` is `a = (b = 3)`):

```
body        = { declaration | statement }        (an ND_BLOCK: its items in list)
declaration = "int" NAME [ "=" expr ] ";"         (ND_DECL; init is the expr)
statement   = "return" expr ";"                  (ND_RETURN)
            | expr ";"                           (ND_EXPR)
            | ";"                                (ND_EMPTY)
expr        = equality [ "=" expr ]              (ND_ASSIGN: lhs = rhs)
primary     = NUMBER | "(" expr ")" | NAME       (ND_VAR)
```

The `ND_FUNC`'s `body`, an `ND_RETURN` until now, is now this `ND_BLOCK`
(even for a body that is only `return 2;`), so the code generator walks
its `list`. The parser accepts any expression left of `=`; `resolve`
refuses anything but a variable (`(a) = 3` is fine, as in C: the
parentheses leave just the `ND_VAR`).

**resolve.c.** Walk each function once, before any code is written. Each
`ND_DECL` gets the function's next slot (0, 1, 2, ... in the order the
declarations come) and each `ND_VAR` the slot of its declaration;
`ND_FUNC`'s `slots` is how many there are. Declare a name before you walk
its initializer, as C does. Errors (exit 1): a name not declared (or used
before its declaration), a name declared twice, the left side of `=` not a
variable, more than 506 slots in one function. Each message names the line
of the node it is about: the use, the second declaration, the `=`, the
507th declaration. Until compiler-if a function has one scope, so the
`Scope` type in `resolve.c` can wait.

The code generator never counts: it reads `slots` from the `ND_FUNC` and
`slot` from each `ND_DECL` and `ND_VAR`. That is why `resolve` runs first:
the frame's size is the first thing the code prints.

**Code.** Every function now has a frame; `size` is `4 * (2 + slots)`
rounded up to a multiple of 16; slot k is at `-12-4k(s0)`, `ra` at
`-4(s0)`, the caller's `s0` at `-8(s0)`:

```
    .globl main
main:
    addi sp, sp, -16       # the prologue (size 16 for 0, 1 or 2 slots)
    sw ra, 12(sp)
    sw s0, 8(sp)
    addi s0, sp, 16
    ...                    # the body
    li a0, 0               # falling off the end returns 0
.Lreturn_main:
    lw ra, 12(sp)          # the epilogue
    lw s0, 8(sp)
    addi sp, sp, 16
    ret
```

For any size the prologue is `addi sp, sp, -SIZE`, `sw ra, SIZE-4(sp)`,
`sw s0, SIZE-8(sp)`, `addi s0, sp, SIZE` (3 slots: 4 * 5 = 20, so SIZE is
32 and `sw ra, 28(sp)`), and the epilogue loads `ra` and `s0` from the
same places and adds SIZE back. `s0` points just above the frame and stays
there, while the pushes of the temporaries move `sp` below it: that is why
a variable is addressed from `s0`, never from `sp`.

`return e;` is e's code and `j .Lreturn_main`. A variable is `lw a0,
OFF(s0)`; an assignment is the right side's code and `sw a0, OFF(s0)`,
which leaves the value in `a0`, so `=` is an expression. A declaration with
a value is the same store; one without prints nothing. An expression
statement is the expression's code. The `li a0, 0` before `.Lreturn_main`
is what C promises for `main` alone: a `main` that falls off the end
returns 0 (for any other function the value would be undefined, so no test
uses it).

### compiler-if: `if`, blocks, `&&` and `||` (`check-if`)

**Tokens:** the keywords `if`, `else`; `&&`, `||`.

**Grammar:**

```
statement = ... | "{" { declaration | statement } "}"        (ND_BLOCK)
          | "if" "(" expr ")" statement [ "else" statement ] (ND_IF)
expr      = or [ "=" expr ]
or        = and { "||" and }                                 (ND_OR)
and       = equality { "&&" equality }                       (ND_AND)
```

A declaration is not a statement: `if (1) int a = 2;` is an error. An
`else` belongs to the nearest `if`.

**Scopes.** A block is a scope: its names hide outer ones until the `}`,
and a name may be declared again in an inner block (it gets a new slot).
Keep the scopes as a chain: each a linked list of its names, pointing to
the scope around it. A use looks in the innermost scope first, then in each
scope around it, out to the function's own; a name declared in a block is
gone after its `}` (a use there is "not declared"). "Declared twice" looks
in the innermost scope only. Slots are never given back: a later block,
even a sibling of the first, gets new slots, and `slots` counts them all.

**Labels.** One counter for the whole file (not one per function); each
`if`, `&&` and `||` takes one number when its code starts, before its
children's code, and all its labels use that number. GNU as refuses a
label defined twice (two definitions at the same address, one right under
the other, slip through; any other repeat is an error), so two nodes must
never share a number. The course's
names:

```
if without else:  <cond>; beqz a0, .Lend<n>; <then>; .Lend<n>:
if with else:     <cond>; beqz a0, .Lelse<n>; <then>; j .Lend<n>;
                  .Lelse<n>: <else>; .Lend<n>:
a && b:           <a>; beqz a0, .Lshort<n>; <b>; .Lshort<n>: snez a0, a0
a || b:           <a>; bnez a0, .Lshort<n>; <b>; .Lshort<n>: snez a0, a0
```

The right side of `&&` and `||` runs only when needed; the tests see that
through assignments (`0 && (a = 5)` leaves `a` alone). The `snez` at
`.Lshort<n>` turns whatever value reached it into 0 or 1, because `&&` and
`||` give 1, not the right side's value: `2 && 3` is 1, `0 || 5` is 1.

### compiler-loops: `while`, `for`, `break`, `continue` (`check-loops`)

**Tokens:** the keywords `while`, `for`, `break`, `continue`.

**Grammar:**

```
statement = ... | "while" "(" expr ")" statement                       (ND_WHILE)
          | "for" "(" ( declaration | [ expr ] ";" ) [ expr ] ";" [ expr ] ")" statement  (ND_FOR)
          | "break" ";" | "continue" ";"
```

A `for`'s first part is an `ND_DECL`, an `ND_EXPR` or nothing; a missing
condition means "always". A `for` is a scope of its own, around its first
part and its body. The step is a bare expression in `step`, with no
`ND_EXPR` around it (only the first part is wrapped, as it may be a
declaration instead). `break` or `continue` outside a loop is an error
(`resolve`).

**Code**, with a stack of the loops around the current statement:

```
while:  .Lcontinue<n>: <cond>; beqz a0, .Lbreak<n>; <body>; j .Lcontinue<n>; .Lbreak<n>:
for:    <init>; .Ltop<n>: <cond>; beqz a0, .Lbreak<n>; <body>;
        .Lcontinue<n>: <step>; j .Ltop<n>; .Lbreak<n>:
```

A `while` or `for` takes its number from the same counter when its code
starts (a `for`: before its first part). Push the loop on the stack when
its code starts and pop it when its code ends, so that a `break` after an
inner loop leaves the outer one. `break` is `j .Lbreak<n>` and `continue`
`j .Lcontinue<n>` of the innermost loop. In a `for`, `continue` runs the
step, then the test. A loop that never ends stops at the step limit: the
Part 17 emulator prints a line starting `emu: stopped:` on stderr and exits
with 1, and the test fails.

### compiler-functions: functions and calls (`check-functions`)

**Tokens:** `,`.

**Grammar:**

```
program  = { function } END
function = "int" NAME "(" params ")" ( "{" { declaration | statement } "}" | ";" )
params   = "void" | "int" NAME { "," "int" NAME }       (at most 8)
primary  = ... | NAME "(" [ expr { "," expr } ] ")"     (ND_CALL)
```

A file is now any number of functions with any names: compiler-1's "only
`main`" check goes. `parse` returns the first `ND_FUNC`; the others follow
through `next`, in the order of the file. A function that ends in `;` is a
declaration (a prototype; its `body` is NULL), one with `{ ... }` a
definition. The parameters are `ND_DECL` nodes, each with the line of its
`int`, in the `ND_FUNC`'s `list`, and `count` is how many. A ninth
parameter is refused ("unsupported", on the line of its `int`): s2cc passes
arguments in a0-a7 only. `int f()` is refused too: write `int f(void)`. A
function inside another is an error the grammar already finds (after `int
f`, a `(` where `;` or `=` should be).

In an expression, a name followed by `(` is a call: an `ND_CALL` with the
line of the name, its arguments in `list` and `count` of them. A name with
no `(` after it is an `ND_VAR`, as before. `f(1, 2,)` is an error (no
expression before the `)`).

**resolve.c.** Walk the functions in the order of the file, and keep a list
of the functions declared so far: name, number of parameters, defined yet?
For each `ND_FUNC`, declaration or definition:

- a name already in the list with a different number of parameters is an
  error, and so is a second definition, each on the line of the later
  function's `int`. Declaring a function again with the same number of
  parameters is fine (the names may differ), before its definition or
  after it;
- add the name to the list (or mark it defined) before you walk the body,
  so that a function may call itself.

In a definition the parameters are slots 0, 1, ... in their order, and they
share one scope with the body's own declarations: `int f(int a) { int a; }`
and `int f(int a, int a)` are "declared twice", on the line of the second
`int`. So the body's own `{` opens no scope: walk its items in the scope of
the parameters (compiler-if's "a block is a scope" is for the blocks inside
it). A block inside the body may hide a parameter, like any other name.
`slots` counts the parameters and the variables together:
`int f(int a, int b) { int c; ... }` has 3 slots, so its frame is 32 bytes.

A call is checked where it is, and each error is on the line of the called
name, even when its statement started on an earlier line:

- a variable of that name is visible there: "is a variable, not a
  function" (`int a = 1; return a();`);
- the name is not in the list yet: a call must come after a declaration
  or a definition of the function, earlier in the file (two functions
  that call each other need a declaration of the second one above the
  first);
- the number of arguments differs from the number of parameters (a call
  with nine arguments is always wrong).

A function's name used as a variable (no `(` after it) is an error on the
line of that name, when no variable of that name is visible there. Look for
a variable first, for a use and for a call alike: a variable hides a
function of the same name, as in C (`int f = 1; return f;` returns 1, and
`f(2)` there is "is a variable, not a function"). A declaration with no definition in the file is fine:
the linker finds the function in another file. That is how the tests call
`putchar` (`tests/rt/lib.c`), `sp_aligned` (`tests/rt/check.s`) and the
functions of a test's `NAME_client.c`: the test declares each one, as in
`int putchar(int c);`.

**Code.** Only definitions print anything. Each gets `.globl NAME`,
`NAME:`, compiler-locals' prologue with SIZE from its `slots` (parameters
included), and a return label of its own, `.Lreturn_NAME`: `return` in `f`
is `j .Lreturn_f`. Keep the `li a0, 0` before every `.Lreturn_NAME`: only
`main` falling off its end is tested (it returns 0); for any other
function C leaves the value undefined, and no test uses it. The label
counter of compiler-if is still one for the whole file: if it started
again in each function, two functions with an `if` would both define
`.Lend0`, and GNU as refuses the file.

Right after the prologue, store each parameter in its slot, in order:
`sw a0, -12(s0)`, `sw a1, -16(s0)`, ... up to `sw a7, -40(s0)`. From there
on a parameter is a variable like any other.

A call `f(e1, ..., en)`: for each argument, from left to right, its code and
a 16-byte push (as for a temporary); then pops into `a(n-1)`, ..., `a1`,
`a0` (the last one pushed is the last argument); then `call f`. The result
is in `a0`. Push them all first, because an argument's own code may call a
function, and a callee may change every one of a0-a7 and t0-t6. With no
arguments a call is just `call f`. `f(3, 4)`:

```
    li a0, 3
    addi sp, sp, -16
    sw a0, 0(sp)
    li a0, 4
    addi sp, sp, -16
    sw a0, 0(sp)
    lw a1, 0(sp)
    addi sp, sp, 16
    lw a0, 0(sp)
    addi sp, sp, 16
    call f
```

Every value that waits for its partner is on the stack, not in a register,
so no register needs saving around a call: the callee may change a0-a7 and
t0-t6, and your code never reads one of them after the call before writing
it. Every push is 16 bytes and every frame a multiple of 16, so `sp` is a
multiple of 16 at every `call`, as the calling convention wants. The tests
check it: `valid/sp_aligned` and `valid/sp_aligned_args` call
`sp_aligned()` under pushed temporaries and arguments (and the text check
still fails any `addi sp, sp, N` whose N is not a multiple of 16). The
other side of the convention: `ra` and `s0` must be back as they were when
a function returns, which the prologue and epilogue do. The gcc -O0 code of
a client keeps its variables at `s0`, so an epilogue that does not restore
`s0` breaks it.

**The tests with a client.** `valid/NAME_client.c` is C compiled by gcc -O0
and linked with your `NAME.s`; it is the caller or a callee:

- `fact_lib` and `library_add` have no `main`: the client's `main` calls
  your `fact` or `add_mul` and keeps a variable of its own in its frame
  across the call;
- `library_calls_back`: the client's `main` calls your `quad`, which calls
  `twice_c`, defined in the client (your file only declares it).

Every other valid test has its own `main`. The lines of `unsupported/`
(nine parameters, `int f()`) are not checked: gcc accepts both, so there is
no line of gcc's to compare.

## What s2cc does not compile

`int` only: no pointers, arrays, `char`, globals, strings, `++`, `+=`, `&`,
`|`, `^`, `<<`, `?:`, `do`, `switch`, `goto`; decimal numbers only (`0x10`
is an error, `010` is ten), up to 2147483647
(write `-2147483647 - 1` for the smallest `int`); at most 8 parameters;
`(void)` for no parameters.
