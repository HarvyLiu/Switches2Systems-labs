# The bug hunt: which stage broke it?

Three friends built the same chain as you: a compiler, a startup file, an
assembler and an emulator. Each one's chain gets one program wrong, and
each time the mistake is in a different stage. Your job is to name the
stage before you look for the line. Do not guess from the symptom: swap
one stage for one you trust, run again, and see whether the result
changes.

The stages you trust: your own `s2cc`, `crt0.s`, `s2as` and emulator
(they pass `make test`), GNU's assembler and linker (`make gnu`, `make
cmp`), and gcc as a compiler (`make gcc`). Every command below runs in
this lab's folder; `../emu/emu` stands for your emulator (config.mk's
`EMU`).

## Case 1: a triangle with one star

`1/prog.c` should draw a triangle of stars, four rows, and return 10, the
number of stars. The friend's compiler wrote `1/prog.s`. With their own
startup file and assembler, the program printed one `*` and exited with
status 1.

Things to try:

```
make run S=bughunt/1/prog.s     # their .s, your crt0.s and your s2as
make gnu S=bughunt/1/prog.s     # their .s, your crt0.s and GNU's assembler
make run F=bughunt/1/prog.c     # your compiler instead of theirs
```

## Case 2: thirty kilometers

`2/prog.c` adds 3000 meters ten times and returns the kilometers, 30. The
friend's whole program, their startup code and what their compiler made of
`prog.c`, is `2/whole.s`; their assembler turned it into
`2/whole.text.bin`. Run that image on your emulator:

```
../emu/emu -n 1000000 bughunt/2/whole.text.bin; echo "exit status: $?"
```

(Their startup code has no `putchar`; this program prints nothing.) Then:

```
make run W=bughunt/2/whole.s    # the same whole.s through your s2as
make cmp W=bughunt/2/whole.s IMG=bughunt/2/whole.text.bin
                                # their image against GNU's, from the same whole.s
```

## Case 3: OK, then a fault

`3/prog.c` prints `OK` and a newline, then returns 5. The friend's
compiler wrote `3/prog.s`. Their build put it and their startup code into
one file, `3/whole.s`, and their assembler turned that into
`3/whole.text.bin`:

```
../emu/emu -n 1000000 bughunt/3/whole.text.bin; echo "exit status: $?"
```

Then:

```
make run F=bughunt/3/prog.c     # your compiler: is your .s the same as theirs?
diff build/run/prog.s bughunt/3/prog.s
make run S=bughunt/3/prog.s     # their .s through your crt0.s and s2as
make run W=bughunt/3/whole.s    # their whole.s through your s2as
make cmp S=bughunt/3/prog.s IMG=bughunt/3/whole.text.bin
                                # their image against GNU's (your crt0.s + their .s)
../emu/emu -d bughunt/3/whole.text.bin | head -n 4
```

## When you have named the stage

Say which stage, and what in it is wrong, in one sentence each. There is
nothing to fix in this folder: the mistakes are in the friends' tools.
