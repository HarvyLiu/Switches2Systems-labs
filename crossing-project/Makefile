# Makefile for labs/crossing-project: the pedestrian crossing on the board,
# driven by a 10 ms timer tick, BTN0's interrupt and the UART's (Part 29's
# project). The images run on the board in the browser (BoardRunner on the
# course page): nothing here runs them.
#
#   make                 build crossing.text.bin and crossing.data.bin
#   make test-fsm        checkpoint 1: fsm.c on your own computer, with the sanitizers
#   make test-debounce   checkpoint 2: debounce.c, the same way
#   make test-log        checkpoint 3: log.c, the same way
#   make asm             main as gcc compiles it at -O2
#   make test-gap        checkpoint 3: main switches interrupts off around its check and the wfi
#   make test            all four, and the header check
#   make clean

CROSS   ?= riscv64-unknown-elf-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
-include config.mk
.DEFAULT_GOAL := all

# The Part 17 flags, with zicsr added to -march: csrr, csrw, csrs and csrc
# are the Zicsr extension (csr.h), which plain rv32im does not include.
ARCH    := -march=rv32im_zicsr -mabi=ilp32
OPT     ?= -O2
CFLAGS  := $(ARCH) $(OPT) -g -std=c17 -Wall -Wextra -ffreestanding
LDFLAGS := $(ARCH) -nostdlib -T link.ld
LDLIBS  := -lgcc

# The host tests run on this computer, with the sanitizers, and are stopped
# if they run longer than TIMEOUT (a loop that never ends fails, not hangs).
HOSTCC     ?= gcc
HOSTCFLAGS := -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -fno-sanitize-recover=undefined
TIMEOUT    ?= timeout 10

PROG := crossing
OBJS := start.o trap.o crossing.o fsm.o debounce.o log.o ring.o
HEADERS := board.h csr.h fsm.h debounce.h log.h ring.h

all: $(PROG).text.bin $(PROG).data.bin

%.o: %.s
	$(CC) $(ARCH) -c $< -o $@

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

$(PROG).elf: $(OBJS) link.ld
	$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

# The program image: two raw files, as in Part 17.
$(PROG).text.bin: $(PROG).elf
	$(OBJCOPY) -O binary -j .text $< $@

$(PROG).data.bin: $(PROG).elf
	$(OBJCOPY) -O binary -j .rodata -j .data $< $@

# What gcc makes of crossing.c at -O2, as in the interrupt-io lab.
# -fno-asynchronous-unwind-tables leaves out debugger notes (.cfi lines);
# make asm also leaves out the # lines gcc puts around each csr.h instruction.
crossing-O2.s: crossing.c $(HEADERS)
	$(CC) $(ARCH) -O2 -std=c17 -ffreestanding -fno-asynchronous-unwind-tables -S $< -o $@

asm: crossing-O2.s
	@awk -v fn=main -f tools/showfunc.awk crossing-O2.s | grep -v '^[[:space:]]*#'

tests/test_fsm: tests/test_fsm.c fsm.c fsm.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_fsm.c fsm.c -o $@

tests/test_debounce: tests/test_debounce.c debounce.c debounce.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_debounce.c debounce.c -o $@

tests/test_log: tests/test_log.c log.c log.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_log.c log.c -o $@

test-fsm: tests/test_fsm
	@$(TIMEOUT) ./tests/test_fsm

test-debounce: tests/test_debounce
	@$(TIMEOUT) ./tests/test_debounce

test-log: tests/test_log
	@$(TIMEOUT) ./tests/test_log

test-gap: crossing-O2.s
	@bash tests/check-gap.sh

# Compiled, never run: -Werror turns any warning into a failure.
CHECK_HEADERS = if $(CC) $(CFLAGS) -Werror -c tests/headers.c -o /dev/null; then \
	  echo "PASS  headers: board.h, csr.h, fsm.h, debounce.h, log.h and ring.h compile together for the board"; \
	else echo "FAIL  headers: board.h, csr.h, fsm.h, debounce.h, log.h and ring.h do not compile together"; false; fi

test-headers:
	@$(CHECK_HEADERS)

test: tests/test_fsm tests/test_debounce tests/test_log crossing-O2.s
	@$(TIMEOUT) ./tests/test_fsm; f=$$?; $(TIMEOUT) ./tests/test_debounce; d=$$?; \
	  $(TIMEOUT) ./tests/test_log; l=$$?; bash tests/check-gap.sh; g=$$?; $(CHECK_HEADERS); h=$$?; \
	  if [ $$f -eq 0 ] && [ $$d -eq 0 ] && [ $$l -eq 0 ] && [ $$g -eq 0 ] && [ $$h -eq 0 ]; then echo "crossing-project: all tests pass."; else exit 1; fi

clean:
	rm -f *.o *.elf *.bin crossing-O2.s tests/test_fsm tests/test_debounce tests/test_log

.PHONY: all asm test test-fsm test-debounce test-log test-gap test-headers clean
.SECONDARY:
