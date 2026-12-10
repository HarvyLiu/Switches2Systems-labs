# assembler: s2as, your own assembler (Part 36)

In Part 8 you assembled programs by hand, on paper, in two passes. Here
you write a C program that does it: `s2as` reads one RV32 assembly file
and writes the two image files your emulator from Parts 16 and 17 loads.
Chapter 36.1 builds the front half (tokens, pass 1, the symbol table) and
chapter 36.2 the back half (encoding, pass 2, the image files). It is one
folder for both chapters: in 36.2 you go on with your own 36.1 code.

| Checkpoint | Chapter | You write | Check with |
|---|---|---|---|
| 0. Tokens | 36.1 | `tokens.c` | `make test-tokens` |
| 1. Symbol table | 36.1 | `symtab.c`, `pass1.c` | `make test-symbols` |
| 2. Encoders | 36.2 | `encode.c` | `make test-encode` |
| 3. Bytes | 36.2 | the second half of `pass2.c`, `image.c` | `make test-bytes` |
| 4. Errors | 36.2 | nothing new: what 3 refuses | `make test-errors` |
| 5. Run it | 36.2 | nothing new: your images on your emulator | `make test-run` |

## What is here

- `s2as.h`: the types, the limits and every function's signature, given.
- `main.c` (given): the command line and the passes. Each pass opens the
  file and reads it from the start, line by line, as you did on paper.
- `util.c` (given): `error_at` (every error message goes through it),
  `parse_reg`, the sizes and bytes of the directives, `.string`'s escapes.
- `tokens.c`, `symtab.c`, `pass1.c`: yours in 36.1.
- `encode.c`, `image.c` and the second half of `pass2.c` (from the line
  `YOUR PART`): yours in 36.2. The first half of `pass2.c` is given: the
  instruction table, the operand helpers and the driver of pass 2.
- `tests/`: the test programs and what each must give, and `check.sh`.

Every function you write starts as a stub that calls `todo()`, which
prints `TODO: ... is not written yet` and exits with status 3. Each stub
has a `TODO` comment naming its checkpoint (`TODO tokens`,
`TODO symbols`, `TODO encode`, `TODO bytes`).

## The commands

```
make                     build ./s2as
./s2as -t PROG.s         print the tokens of each line (checkpoint 0)
./s2as -s PROG.s         print the symbol table (checkpoint 1)
./s2as PROG.s [OUT]      write OUT.text.bin and OUT.data.bin (36.2);
                         without OUT, the files go in the current
                         folder: ./s2as tests/progs/sort.s writes
                         sort.text.bin and sort.data.bin here
make test-tokens         (and test-symbols, test-encode, test-bytes,
                         test-errors, test-run) one checkpoint's tests
make test                all six in order; stops at the first that fails
make test-gnu            your images against GNU as + ld (not in make test)
make diff P=NAME         your image of tests/progs/NAME.s against the
                         course's, as two listings from your emulator
make clean               remove ./s2as and build/
```

`s2as` exits with 0; 1 if the program has an error (the messages are on
stderr, and no image file is written); 2 if a file cannot be opened or
written (no image file is left behind then either), or the command line
is wrong. Pass 2 runs only if pass 1 found no error.

The expected files in `tests/progs/` are listed with their checksums in
`tests/progs/SUMS`, and every test target checks them first: if one was
changed (say, by an `./s2as PROG.s OUT` that wrote over it), it names the
file, and you get it back from the course's copy of the lab.

`./s2as` is built with AddressSanitizer and UBSan (Part 14). The tests
run it with `ASAN_OPTIONS=exitcode=99` and `UBSAN_OPTIONS=exitcode=99`, so
a sanitizer report makes it exit 99 and the test says "crashed?", never
"s2as refused the program". Every run has a time limit.

`make test-run` and `make diff` need your emulator from Part 17,
`../emu/emu` unless you say otherwise: `make test EMU=path/to/emu`, or a
line `EMU = path/to/emu` in a file `config.mk` here. It must be your
finished one, the emulator that passed Part 17's tests (it loads the two
image files). Checkpoints 0 to 4 do not use it: with a missing or
unfinished emulator they still pass, and only `make test-run` (so also
the end of `make test`) fails, saying what is missing.

## The language s2as reads

The course's own subset of the assembly you wrote in Parts 6 to 17:

- One statement per line: an instruction or a directive, with any number
  of labels before it, or labels alone, or nothing.
- A label is a name and a colon: `loop:`. A name starts with a letter,
  `_` or `.` and goes on with letters, digits, `_` and `.`: `.L4`,
  `sort_show`, `x9`. Names are case-sensitive.
- `#` starts a comment, to the end of the line (but not inside a string).
- Numbers: decimal (`42`, `-4`) and hexadecimal (`0x10`, `0XFFFF8000`,
  `-0x10`), at most 0xffffffff either way. No character or binary literals.
- Registers: `x0` to `x31` and the ABI names (`zero ra sp gp tp t0-t6
  s0-s11 a0-a7`, and `fp` for `s0`).
- Directives: `.text`, `.data`, `.globl NAME` (accepted, ignored),
  `.word`, `.half`, `.byte` (numbers separated by commas), `.string "..."`
  (the bytes and a 0; escapes `\n \t \r \0 \\ \" \'`), `.space N` (N zero
  bytes), `.align N` (zero bytes up to the next multiple of 2^N; in
  `.text`, whole padding words are `nop`). Values are not aligned for you.
- Every RV32IM instruction, and the pseudo-instructions of checkpoint 3.
- No expressions (`label+4`), no `%hi` or `%lo`, no `.equ`, no `.section`,
  no numeric labels (`1:`). A program is one file; `s2as` is its own linker.

The memory map is your emulator's: the code goes from `0x00010000`
(`TEXT_BASE`, at most 64 KiB) and the data from `0x00020000`
(`DATA_BASE`, at most 384 KiB). Both are in `s2as.h`.

# Chapter 36.1

## Checkpoint 0: tokens (`tokens.c`)

A token is one word of a line: a mnemonic, a register, a number, a comma.
`tokenize()` splits a line into tokens, so that nothing after it looks at
characters again. `s2as.h` has the types: `enum kind` (seven kinds),
`struct token` (its kind, its text and, for a number, its value) and
`struct line` (its number and its tokens).

**`int tokenize(const char *text, int num, struct line *ln)`** sets
`ln->num` to `num` and fills `ln->tok` and `ln->ntok`. Go along the line
one character at a time, reading each as an `unsigned char`:

| Characters | Token |
|---|---|
| space, tab, CR, LF | none: skip them |
| `#` | none: the rest of the line is a comment |
| `,` `:` `(` `)` | `T_COMMA`, `T_COLON`, `T_LPAREN`, `T_RPAREN` |
| a letter, `_` or `.`, then letters, digits, `_`, `.` | `T_NAME` |
| a digit, or `-` followed by a digit | `T_NUM` (below) |
| `"` up to the next `"` | `T_STRING` (below) |
| anything else (`@`, `$`, a lone `-`, a byte above 127) | an error |

- A token's `text` is exactly the characters it was made from, and ends in
  `'\0'`; a string token's text keeps its quotes and its backslashes.
- **Numbers.** An optional `-`, then either `0x` or `0X` and one or more
  hex digits (either case), or one or more decimal digits. Read the value
  yourself, digit by digit (`v = v * 10 + digit`, or `* 16` for hex;
  no `strtol`), into an `int64_t`, and stop with an error as soon as it
  passes `NUM_MAX` (0xffffffff). The number ends at the first character
  that is not one of its digits; if that character is a letter, digit,
  `_` or `.`, the number is bad: `12ab`, `0x`, `0xg1`, `0b101` are errors.
- **Strings.** From the opening `"` to the next `"`; a backslash takes the
  character after it along, so `"say \"hi\""` is one token. A string that
  reaches the end of the line first is an error.
- **Errors.** At the first mistake, call `error_at(num, "...")` once (the
  wording is yours), keep no tokens for the line, and return -1. More than
  `MAX_TOKENS` (64) tokens, or a token of more than 127 characters, is
  also an error. Otherwise return 0.

**`int read_line(FILE *f, int *num, struct line *ln)`** reads the next line
of `f` with `fgets` into a `char buf[MAX_LINE]` (256), adds 1 to `*num` and
tokenizes the line into `ln`. It returns 1 when `ln` holds a line (even
one with no tokens), and 0 at the end of the file. A line has at most 254
characters before its newline (a CR counts): if `fgets` filled the buffer
(`strlen(buf) == MAX_LINE - 1`) and the last character is not `'\n'`, the
line is too long. Call `error_at`, then call `fgets` again until a chunk
ends in `'\n'` or the file ends (that whole line counts as one line), and
go on with the next line. Check `strlen` before you look at a chunk's last
character: a chunk can start with a 0 byte, and then its length is 0. After an error (too long, or `tokenize` returned
-1), skip the line and read the next one: `read_line` only returns lines
without errors.

**`const char *kind_name(enum kind k)`** gives the name `-t` prints:
`NAME`, `NUM`, `STRING`, `COMMA`, `COLON`, `LPAREN` or `RPAREN`.

`./s2as -t PROG.s` (printing is in `main.c`) prints one line for each
source line that has tokens: its number, a colon, then each token as
`KIND(text)`, with `=value` after a number. Lines without tokens print
nothing. Errors go to stderr; the exit status is 1 if there was one.

```
$ ./s2as -t tests/tokens/lines.s | head -n 2
2: NAME(_start) COLON(:)
3: NAME(loop) COLON(:) NAME(addi) NAME(t0) COMMA(,) NAME(t0) COMMA(,) NUM(-1)=-1
```

`make test-tokens` runs `./s2as -t` on `tests/tokens/lines.s`,
`tests/tokens/bad.s` (a mistake on many of its lines), `tests/progs/sort.s`
(Part 8's sort), `tests/progs/tricky.s` and a copy of `tricky.s` with CR LF
line endings, made at test time. For each it compares stdout with
`tests/tokens/NAME.tok`, and the line numbers of the messages on stderr
with `tests/tokens/NAME.err` (one per error, in order), and checks the
exit status.

## Checkpoint 1: the symbol table (`symtab.c`, `pass1.c`)

**Pass 1** goes through the file once and gives every label an address.
It needs two counters, because the code and the data go to different
places: `counter[SEC_TEXT]` starts at `TEXT_BASE` (0x00010000) and
`counter[SEC_DATA]` at `DATA_BASE` (0x00020000); `section` says which one
the next line uses, and starts as `SEC_TEXT`. **Pass 2** reads the file
again; in 36.1 it only checks that every label used is defined.

`main.c` calls, for `./s2as -s PROG.s`: `start_pass()`, then
`count_line(&ln, 1)` for each line (pass 1); if there was no error,
`start_pass()` again and `pass2_line(&ln, 0)` for each line (pass 2: in
`pass2.c`, given; it calls your `count_line(&ln, 2)` and
`check_labels(&ln)`); then, if there was still no error,
`print_symbols()`.

The symbol table (`symtab.c`; the table itself is yours: an array of
structs is enough, a linked list also works):

- **`int define_label(const char *name, uint32_t addr, int line)`** adds a
  label. If the name is already there, call `error_at(line, ...)` (your
  message should name the line of the first definition) and return -1.
  More than `MAX_SYMS` labels is an error too. Otherwise return 0.
- **`int find_label(const char *name, uint32_t *addr)`**: 1 and the
  address if the name is defined, else 0.
- **`void print_symbols(void)`** prints one line per label in the order
  they were defined: `printf("%08x %s\n", address, name)`.

Pass 1 (`pass1.c`):

- **`void start_pass(void)`** sets both counters to their start and
  `section` to `SEC_TEXT`.
- **`int skip_labels(const struct line *ln)`** returns the index of the
  first token after the labels at the start of the line: each label is a
  `T_NAME` followed by a `T_COLON`, and there may be several (`one: two:`).
  For a line of labels only, that is `ln->ntok`.
- **`int li_words(int64_t value)`**: how many words `li rd, value` makes.
  First, a value from 0x80000000 to 0xffffffff is the same 32 bits as a
  negative number: subtract 0x100000000 from it. Then: 1 if the value fits
  in 12 signed bits (-2048 to 2047: one `addi`), 1 if its low 12 bits are
  0 (one `lui`), otherwise 2 (`lui` + `addi`). Pass 2 expands `li` with
  this same function (36.2), so the two passes always agree.
- **`void count_line(const struct line *ln, int pass)`**, for one line:
  - in pass 1 only, define each label at `counter[section]`;
  - if nothing follows the labels, stop;
  - if the next token is not a `T_NAME`, report an error and stop (add
    nothing). Report it in pass 1: pass 2 runs only after a pass 1
    without errors, so it never meets such a line;
  - a name starting with `.` is a directive: call
    `directive_size(ln, first, counter[section])` (from `util.c`) for
    every directive, `.text` and `.data` included, so that it checks the
    line (`.text foo` is an error); it reports its own errors and returns
    -1 then: add nothing. Otherwise `.text` and `.data` switch `section`
    (and add nothing), and any other directive adds the size it returned;
  - anything else is an instruction (pass 1 does not check which): add
    8 for `la`; `4 * li_words(value)` for `li` written `li REG, NUMBER`
    (exactly four tokens); 4 for any other instruction, `call`
    included (`call` is one `jal`), and 4 for any other form of `li`
    (`li a0, label`, a missing operand): pass 2 reports those.
- **`int check_labels(const struct line *ln)`**, pass 2's first job: on an
  instruction line (not a directive, not labels only), every `T_NAME`
  after the mnemonic that is not a register (`parse_reg` returns -1) must
  be a defined label. Report each one that is not with `error_at` and
  return -1; otherwise return 0. A directive line is skipped whole: a name
  in `.word` is not a label use (there it is an error that
  `directive_size` reports, since `.word` takes only numbers).

`make test-symbols` runs `./s2as -s` on every program in `tests/progs/`
(and on `tricky.s` with CR LF endings) and compares the output with
`tests/progs/NAME.sym`, starting with Part 8's sort. `tricky.s` has two
labels on a line, tabs, `0X`, `.align` that pads and no newline at the
end; `li2.s` has a label after each `li`, so that pass 1's sizes show.
Then four broken programs must be refused: `tests/errs/dup.s` and
`e5-twice.s` (a label defined twice), `undef.s` and `e4-undefined.s` (a
label never defined). For those it checks the exit status (1), that the
first message starts `tests/errs/NAME.s:LINE: error:` with the line
`tests/errs/lines.txt` gives, and that no table was printed. It never
checks the wording of a message.

# Chapter 36.2

## Checkpoint 2: the encoders (`encode.c`)

Each encoder puts already-checked fields together into one 32-bit word,
with shifts, masks and `|`. Compute on `uint32_t`: convert a signed
immediate first (`uint32_t v = (uint32_t)imm;`, well defined), then shift
(shifting a negative `int32_t` left is undefined behavior, and UBSan stops
the test). The fields, from bit 31 down to bit 0:

| Format | Fields |
|---|---|
| R `enc_r` | funct7 [31:25], rs2 [24:20], rs1 [19:15], funct3 [14:12], rd [11:7], opcode [6:0] |
| I `enc_i` | imm[11:0] [31:20], rs1, funct3, rd, opcode |
| S `enc_s` | imm[11:5] [31:25], rs2, rs1, funct3, imm[4:0] [11:7], opcode |
| B `enc_b` | imm[12] [31], imm[10:5] [30:25], rs2, rs1, funct3, imm[4:1] [11:8], imm[11] [7], opcode |
| U `enc_u` | imm20 [31:12], rd, opcode (imm20 is the upper 20 bits, 0 to 0xfffff) |
| J `enc_j` | imm[20] [31], imm[10:1] [30:21], imm[11] [20], imm[19:12] [19:12], rd, opcode |

The argument order of each encoder is in `s2as.h` and in `encode.c`: it
is not the order of the fields (`enc_s` and `enc_b` take `opcode, f3,
rs1, rs2, imm`). For B and J, `imm` is the distance in bytes to the target (even, and
signed); bit 0 is not stored. The shifts (`slli`, `srli`, `srai`) are
I-type with funct7 in imm[11:5]: the given `base()` passes them as
`f7 << 5 | shamt`.

`make test-encode` builds `build/test_encode` from `tests/encode/test_encode.c`
and your `encode.c` alone, and checks the 34 words in
`tests/encode/cases.txt`, each made by GNU as and ld: every format, and
the ends of the branch and jump ranges that no course program reaches. A
wrong word is shown in binary, split at its fields.

## Checkpoint 3: pass 2 and the image files (`pass2.c`, `image.c`)

For each line, `main.c` calls the given `pass2_line(&ln, 1)`. It calls
your `count_line(&ln, 2)` (so the counters move as in pass 1) and
`check_labels(&ln)`; then a directive's bytes go out through
`emit_directive()` (given), and an instruction goes to your
`assemble_instruction(ln, first, addr)` with the global `pc` set to
`addr` and `cur_num` to the line's number. Afterwards it checks that the
line wrote exactly the bytes pass 1 counted: if not, it reports "pass 1
counted N bytes for this line, but pass 2 wrote M".

The given half of `pass2.c` has what your half uses (`s2as.h` lists them):

- `emit(word)` stores one word at `pc` with your `put_bytes` and adds 4 to
  `pc`. `base(name, rd, rs1, rs2, imm)` emits one base instruction from
  the table, through your encoders (fields already checked).
- `split_operands(ln, first, ops)` cuts the tokens after the mnemonic at
  the commas into `struct opnd`s and returns how many (-1 after an error);
  `nops_is(n, want, op, usage)` checks the count; `reg_op`, `num_op(o, lo,
  hi, what)`, `mem_op` (`8(sp)` or `(sp)`) and `label_op` (a label's
  address) read one operand, each reporting its own errors.
- `find_spec(name)` finds a base instruction (every RV32IM instruction,
  `fence`, `ecall` and `ebreak`; `NULL` if not one), and
  `base_instruction(spec, ops, n)` checks its operands and emits it. For
  branches and `jal` it calls your `branch_offset`.

Your half:

- **`int32_t branch_offset(uint32_t target, int64_t lo, int64_t hi, const char *op)`**:
  the distance `target - pc` as a signed number. If it is below `lo` or
  above `hi`, report it with `error_at(cur_num, ...)` and return 0. The
  callers pass -4096 to 4094 for branches and -1048576 to 1048574 for
  `jal`. Only the range is checked. A branch to a label that is not on an
  instruction (one before a `.byte` in `.text`, or one in `.data`) can
  give an odd distance; that is the program's mistake, `s2as` does not
  catch it, and no test has one. Bit 0 is not stored, so such a branch
  lands one byte short of its label. GNU as accepts such a branch or
  `jal` too; GNU ld then refuses both ("relocation truncated to fit").
- **`void split_hi_lo(uint32_t value, uint32_t *hi, int32_t *lo)`**: `*lo` is
  the low 12 bits of `value` as a signed number (-2048 to 2047), and `*hi`
  the 20 bits for `lui` or `auipc`, so that `(*hi << 12) + *lo` is `value`
  again, modulo 2^32. Because `addi` sign-extends, `*hi` is one more than
  the upper 20 bits of `value` when bit 11 is set (2048 is `lui 0x1` then
  `addi -2048`). `*hi` must stay within 20 bits (0 to 0xfffff): from
  0xfffff800 up, one more than 0xfffff wraps to 0 (0xfffff800 is `lui 0x0`
  then `addi -2048`). Computing in `uint32_t` and shifting right by 12
  gives that for free; an `int64_t` needs a mask.
- **`int pseudo(const char *op, const struct opnd *ops, int n)`**: if `op`
  is one of these, check its operands, emit it and return 1; else return 0.

| Pseudo-instruction | Is |
|---|---|
| `li rd, value` | `li_words(value)` words; the value must be -2147483648 to 4294967295 (a label is an error: use `la`). Split the 32 bits, `split_hi_lo((uint32_t)value, &hi, &lo)`. Then three cases. One word and the value fits in 12 signed bits (after the same wrap as `li_words`: 0xfffffff0 counts as -16): `addi rd, x0, lo`. One word otherwise (its low 12 bits are 0): `lui rd, hi`. Two words: `lui rd, hi` then `addi rd, rd, lo` |
| `la rd, label` | always `auipc rd, hi` then `addi rd, rd, lo`, split from `label - pc`, where `pc` is the `auipc`'s address |
| `call label` | `jal ra, label` (one word) |
| `j label` | `jal x0, label` |
| `jr rs` | `jalr x0, 0(rs)` |
| `ret` | `jalr x0, 0(ra)` |
| `nop` | `addi x0, x0, 0` |
| `mv rd, rs` | `addi rd, rs, 0` |
| `not rd, rs` | `xori rd, rs, -1` |
| `neg rd, rs` | `sub rd, x0, rs` |
| `seqz rd, rs` | `sltiu rd, rs, 1` |
| `snez rd, rs` | `sltu rd, x0, rs` |
| `beqz rs, label` | `beq rs, x0, label` |
| `bnez rs, label` | `bne rs, x0, label` |
| `bgt a, b, label` | `blt b, a, label` (operands swapped) |
| `ble a, b, label` | `bge b, a, label` |
| `bgtu a, b, label` | `bltu b, a, label` |
| `bleu a, b, label` | `bgeu b, a, label` |

- **`void assemble_instruction(const struct line *ln, int first, uint32_t addr)`**:
  if `addr` is not a multiple of 4, report it and stop (an instruction must
  start on a word). Then `split_operands`; a base instruction goes to
  `base_instruction`; otherwise `pseudo`; otherwise report an unknown
  instruction.

These are the course's expansions, the same as the course's browser
assembler; GNU as and ld make the same bytes when the linker relaxes
(its default), which is what `make test-gnu` checks.

The image (`image.c`; the buffers are given):

- **`void put_bytes(int sec, uint32_t addr, uint32_t value, int n)`**
  stores the low `n` bytes (1, 2 or 4) of `value` at `addr` in section
  `sec`'s buffer, little-endian (the low byte at the lowest address), each
  byte taken with a shift so the order is the same on any machine; then
  grows `text_size` or `data_size` to cover them. `text_bytes[k]` is the
  byte at `TEXT_BASE + k`; `data_bytes[k]` the one at `DATA_BASE + k`.
- **`int write_image(const char *out)`** writes `out.text.bin`
  (`text_size` bytes) and `out.data.bin` (`data_size` bytes; an empty file
  if there is no data), each opened with `fopen(name, "wb")`. Check
  `fopen`, `fwrite` and `fclose`; on a failure `perror(name)` and return
  -1. If `out.text.bin` was written and `out.data.bin` fails, `remove()`
  the text file before you return, so that no half pair is left. Return 0.

`make test-bytes` assembles every program in `tests/progs/` and compares
both files byte for byte with `NAME.text.bin` and `NAME.data.bin`: base
instructions first, then the pseudo-instructions (`pseudo.s`, `li2.s`),
the data, the sort, `tricky.s` (also with CR LF) and last `reach.s`,
whose branches and jumps go near the ends of their ranges, the
pseudo-instructions' (`beqz`, `bgt`, `j`, `call`) included. On a
difference it names the first wrong word; `make diff P=NAME` then shows
your listing beside the course's, from your emulator's `-d`.

## Checkpoint 4: errors

`make test-errors` runs `./s2as` on each file in `tests/errs/`; each has a
mistake that `s2as` must refuse, on the line `tests/errs/lines.txt` gives.
It checks the exit status (1), that the first message starts
`tests/errs/NAME.s:LINE: error:`, and that no image file was written;
never the wording. They are: a label defined twice or never defined; a
branch whose label is out of reach (`e1`, `e1b`, and `beqz` and `bgt` in
`e1c`, `e1d`); immediates, offsets and shift amounts out of range; a
number too big, and a `li` value below -2147483648 (`e2f`); an unknown
mnemonic; a
wrong number of operands; `x32`; and an instruction at an address that is
not a multiple of 4 (`e10`: `.byte 1` before it). GNU as accepts some of
these (it rewrites a far branch, for one); `s2as` refuses them all.

## Checkpoint 5: run it

`make test-run` assembles the 22 course programs that `tests/run/images.txt`
lists and runs each on your emulator (`$(EMU) -n 2000000 NAME.text.bin
NAME.data.bin`, with a screen file for `screen` and `sort`). It checks the
exit status (0; 42 for `exit`; 1 and a message on stderr for the seven
`fault-` programs, which fault on purpose), that nothing else went to
stderr, the console output (`tests/run/NAME.out`) and the screen
(`tests/run/NAME.screen.bin`).

## Comparing with GNU (`make test-gnu`)

`make test-gnu` assembles each test program with GNU as and links it with
ld and your Part 17 `link.ld` (`../bare-metal/link.ld`, or
`LDSCRIPT=path`), relaxation on, then `objcopy` cuts the two image files,
and compares them with yours. `make test-gnu P=path/to/prog.s` does it
for one program of your own. Compare linked images, never a `.o` file: in
an object file `call` is still `auipc` + `jalr`, 8 bytes, and every later
label sits 4 bytes further on.
