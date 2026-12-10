# stages.sh: build collatz one stage at a time, with one gcc command per stage.
# Write each command on the empty line under its comment.
# make test runs this file for you (bash stages.sh), then checks what it made.

# 1. Preprocess collatz.c into collatz.i

# 2. Compile collatz.i into the assembly file collatz.s, without the noise:
#      x86-64: add -fno-asynchronous-unwind-tables -fcf-protection=none
#      ARM64:  add -fno-asynchronous-unwind-tables -fno-unwind-tables

# 3. Assemble collatz.s into the object file collatz.o

# 4. Link collatz.o into the program collatz

