# Makefile for labs/timers-fsm: the Part 4 crossing light as a state table,
# timed by polling the board timer (Part 29). The images run on the board in
# the browser (BoardRunner on the course page): nothing here runs them.
#
#   make             build crossing.text.bin and crossing.data.bin
#   make asm         wait_us() as gcc compiles it at -O2
#   make test-fsm    timer.c and fsm.c on your own computer, with the sanitizers
#   make test-poll   wait_us() at -O2 reads MTIME_LO and calls elapsed() in its loop
#   make test        both, and the header check
#   make clean

CROSS   ?= riscv64-unknown-elf-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
-include config.mk
.DEFAULT_GOAL := all

# The Part 17 flags, with zicsr added to -march as for every Part 29 board
# program (labs/_board). This lab uses no CSR instructions.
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
OBJS := start.o crossing.o fsm.o timer.o wait.o
HEADERS := board.h fsm.h timer.h wait.h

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

# What gcc makes of wait_us() at -O2. -fno-asynchronous-unwind-tables leaves
# out debugger notes (.cfi lines).
wait-O2.s: wait.c board.h timer.h wait.h
	$(CC) $(ARCH) -O2 -std=c17 -ffreestanding -fno-asynchronous-unwind-tables -S $< -o $@

asm: wait-O2.s
	@awk -v fn=wait_us -f tools/showfunc.awk wait-O2.s

tests/test_fsm: tests/test_fsm.c fsm.c fsm.h timer.c timer.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_fsm.c fsm.c timer.c -o $@

test-fsm: tests/test_fsm
	@$(TIMEOUT) ./tests/test_fsm

test-poll: wait-O2.s
	@bash tests/check-poll.sh

# Compiled, never run: -Werror turns any warning into a failure.
CHECK_HEADERS = if $(CC) $(CFLAGS) -Werror -c tests/headers.c -o /dev/null; then \
	  echo "PASS  headers: board.h, fsm.h, timer.h and wait.h compile together for the board"; \
	else echo "FAIL  headers: board.h, fsm.h, timer.h and wait.h do not compile together"; false; fi

test-headers:
	@$(CHECK_HEADERS)

test: tests/test_fsm wait-O2.s
	@$(TIMEOUT) ./tests/test_fsm; f=$$?; bash tests/check-poll.sh; p=$$?; \
	  $(CHECK_HEADERS); h=$$?; \
	  if [ $$f -eq 0 ] && [ $$p -eq 0 ] && [ $$h -eq 0 ]; then echo "timers-fsm: all tests pass."; else exit 1; fi

clean:
	rm -f *.o *.elf *.bin wait-O2.s tests/test_fsm

.PHONY: all asm test test-fsm test-poll test-headers clean
.SECONDARY:
