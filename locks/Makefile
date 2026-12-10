# Makefile for the locks lab (Part 23, "Locks and Atomic Instructions").
#
#   make             build ./count
#   make test        build ./count_san (AddressSanitizer and UBSan) and
#                    ./count_tsan (ThreadSanitizer), and run test.sh on them
#   make xv6lock.o   compile xv6lock.c for RV32 with the A extension, for
#                    riscv64-unknown-elf-objdump -d xv6lock.o
#   make clean       remove everything make built
#
# -pthread: compile and link for POSIX threads.
# -D_POSIX_C_SOURCE=200809L: with -std=c17 alone, glibc hides POSIX names.

CC     := gcc
CFLAGS := -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g -O2 -pthread
# Without -fno-sanitize-recover, a UBSan error would still let the tests pass.
SANFLAGS  := -fsanitize=address,undefined -fno-sanitize-recover=undefined
TSANFLAGS := -fsanitize=thread -O1

RVCC    := riscv64-unknown-elf-gcc
RVFLAGS := -march=rv32ima_zicsr -mabi=ilp32 -O2

SRCS := count.c lock.c lock.h

all: count

count: $(SRCS)
	$(CC) $(CFLAGS) -o $@ count.c lock.c

count_san: $(SRCS)
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ count.c lock.c

count_tsan: $(SRCS)
	$(CC) $(CFLAGS) $(TSANFLAGS) -o $@ count.c lock.c

xv6lock.o: xv6lock.c
	$(RVCC) $(RVFLAGS) -c -o $@ xv6lock.c

test: count_san count_tsan
	@sh ./test.sh

clean:
	rm -f count count_san count_tsan xv6lock.o out.tmp

.PHONY: all test clean
