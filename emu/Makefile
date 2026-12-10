# Makefile for Part 16: a RISC-V emulator in C.
#
#   make                 build ./emu and the checker (check/compare)
#   make check-decode    checkpoint 1, emu-decode:  the disassembler (./emu -d)
#   make check-alu       checkpoint 2, emu-alu:     arithmetic, logic, shifts (./emu -r)
#   make check-control   checkpoint 3, emu-control: branches, jal and jalr
#   make check-memory    checkpoint 4, emu-memory:  loads, stores, multiply, divide
#   make check-devices   the project, emu-devices-project: console, screen,
#                        faults, and the Part 8 sort
#   make check-exit      Part 17: the exit device
#   make test            every checkpoint in order; stops at the first that fails
#   make endian          a small program that shows one word as four bytes
#   make clean           remove everything make built
#
# ./emu is always built with AddressSanitizer and UBSan (Part 14), so a bug
# such as signed overflow or a read past the end of an array stops it with
# a report instead of going unseen.

CC       := gcc
CFLAGS   := -std=c17 -Wall -Wextra -g -O0
# Without -fno-sanitize-recover, a UBSan error would still let ./emu exit 0.
SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=undefined

SRCS := main.c load.c mem.c decode.c disasm.c exec.c
HDRS := cpu.h decode.h

all: emu check/compare

emu: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ $(SRCS)

check/compare: check/compare.c
	$(CC) $(CFLAGS) -o $@ check/compare.c

endian: endian.c
	$(CC) $(CFLAGS) -o $@ endian.c

CHECK := TRAPS=$(if $(filter trap.c,$(SRCS)),yes,no) sh check/run.sh
export KERNEL := $(if $(filter user.c,$(SRCS)),yes,no)
check-decode: emu check/compare
	@$(CHECK) decode

check-alu: emu check/compare
	@$(CHECK) alu

check-control: emu check/compare
	@$(CHECK) control

check-memory: emu check/compare
	@$(CHECK) memory

check-devices: emu check/compare
	@$(CHECK) devices

check-exit: emu check/compare
	@$(CHECK) exit

test: emu check/compare
	@$(CHECK) all

# Part 19, trap-project: first add trap.c to SRCS above. Then make test also
# runs these three after check-exit (the images are in tests/traps):
#   make check-csr       the CSR instructions
#   make check-traps     traps: exceptions, ecall, ebreak and mret
#   make check-timer     the timer, its interrupt, the counters and wfi

check-csr: emu check/compare
	@$(CHECK) csr

check-traps: emu check/compare
	@$(CHECK) traps

check-timer: emu check/compare
	@$(CHECK) timer

# Part 21, kernel-project: add user.c to SRCS too, after trap.c. Then make
# test also runs these three after check-timer, each with ./emu -u (the
# images are in tests/kernel):
#   make check-user      U-mode: mret, ecall, the CSR check and the new CSRs
#   make check-pmp       PMP: TOR, NA4 and NAPOT, locked entries and MPRV
#   make check-kernel    the course kernel: system calls and tasks

check-user: emu check/compare
	@$(CHECK) user

check-pmp: emu check/compare
	@$(CHECK) pmp

check-kernel: emu check/compare
	@$(CHECK) kernel

# Part 35, loading: add elf.c to SRCS too. Then ./emu also runs one ELF
# file, ./emu NAME.elf, and make test runs this checkpoint last (the files
# are in tests/elf):
#   make check-elf       the ELF loader: five files run, 21 are refused

export ELF := $(if $(filter elf.c,$(SRCS)),yes,no)
check-elf: emu check/compare
	@$(CHECK) elf

clean:
	rm -f emu endian check/compare *.screen.bin

.PHONY: all test clean check-decode check-alu check-control check-memory \
  check-devices check-exit check-csr check-traps check-timer \
  check-user check-pmp check-kernel check-elf
