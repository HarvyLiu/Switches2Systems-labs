# Makefile for the other-isas lab: your laptop's own assembly.
#
#   make         build ./sum (with -g, for gdb) and the listings sum.s and
#                sum-O1.s (plus sum-intel.s on x86-64)
#   make test    check your answers.txt against your own build
#   make clean   remove everything make built
#
# The flags that keep the listings readable differ by machine
# (the chapter explains these flags). gcc -dumpmachine names the machine gcc
# builds for: x86_64-linux-gnu or aarch64-linux-gnu.

CC      := gcc
OBJDUMP := objdump
CFLAGS  := -Wall -Wextra -g -O0
MACHINE := $(shell $(CC) -dumpmachine)

ifneq ($(findstring x86_64,$(MACHINE)),)
  ASMFLAGS := -fno-asynchronous-unwind-tables -fcf-protection=none
  LISTINGS := sum.s sum-O1.s sum-intel.s
else
  ASMFLAGS := -fno-asynchronous-unwind-tables -fno-unwind-tables
  LISTINGS := sum.s sum-O1.s
endif

all: sum $(LISTINGS)

sum: sum.c
	$(CC) $(CFLAGS) -o $@ sum.c

sum.s: sum.c
	$(CC) -O0 -S $(ASMFLAGS) -o $@ sum.c

sum-O1.s: sum.c
	$(CC) -O1 -S $(ASMFLAGS) -o $@ sum.c

sum-intel.s: sum.c
	$(CC) -O0 -S -masm=intel $(ASMFLAGS) -o $@ sum.c

sum-O1.o: sum.c
	$(CC) -O1 -c -o $@ sum.c

test: all sum-O1.o
	OBJDUMP=$(OBJDUMP) bash check.sh

clean:
	rm -f sum sum.s sum-O1.s sum-intel.s sum-O1.o

.PHONY: all test clean
