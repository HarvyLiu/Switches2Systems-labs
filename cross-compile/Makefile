# Same C, Different Machines (Part 12)
#
#   make         write sum_to's RV32 assembly at -O0 and -O2, and build ./sizes
#   make test    check your predictions in predict.h, for RV32 and for this computer
#   make clean   remove everything make made
#
# The cross-compiler targets 64-bit RISC-V unless told otherwise, so every
# RISC-V command pins -march=rv32im -mabi=ilp32. It has no C library, so its
# output is only read here (-S and -c), never linked or run.

CC      := gcc
CFLAGS  := -std=c17 -Wall -Wextra -g -O0
RVCC    := riscv64-unknown-elf-gcc
RVFLAGS := -march=rv32im -mabi=ilp32 -std=c17 -Wall -Wextra

all: sum_to-O0.s sum_to-O2.s sizes

sum_to-O0.s: sum_to.c
	$(RVCC) $(RVFLAGS) -O0 -S -o $@ sum_to.c

sum_to-O2.s: sum_to.c
	$(RVCC) $(RVFLAGS) -O2 -S -o $@ sum_to.c

sizes: sizes.c
	$(CC) $(CFLAGS) -o $@ sizes.c

# Both checks run, even when the first one fails; make test fails if either does.
test:
	@status=0; \
	if $(RVCC) $(RVFLAGS) -c -o check_rv32.o check_rv32.c; then echo "PASS  RV32 (ILP32)"; else echo "FAIL  RV32 (ILP32)"; status=1; fi; \
	if $(CC) $(CFLAGS) -c -o check_laptop.o check_laptop.c; then echo "PASS  this computer (LP64)"; else echo "FAIL  this computer (LP64)"; status=1; fi; \
	exit $$status

clean:
	rm -f *.s *.o sizes

.PHONY: all test clean
