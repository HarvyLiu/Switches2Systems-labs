# Makefile for labs/reaction-game-project: the reaction game on the
# ESP32-C3 (Part 30's project).
#
# The program is cross-compiled for the ESP32-C3 (RV32IMC with Zicsr) with
# the course's RISC-V gcc, linked with start.s and ram.ld, and turned into
# an image the chip's ROM bootloader loads with `esptool elf2image`. The
# image runs on Wokwi (diagram.json, with "firmwareOffset": "0") or on a
# real board: nothing here runs it.
#
#   make                  build game.bin
#   make test-game        checkpoint 1: game.c on your own computer, with the sanitizers
#   make test-debounce    checkpoint 2: debounce.c, the same way
#   make test-score       checkpoint 3: score.c (and the given frame.c), the same way
#   make test-play        checkpoint 4: play.c, with stand-ins for the chip's functions
#   make test-headers     the headers compile together for the chip
#   make test             all of them
#   make clean

CROSS   ?= riscv64-unknown-elf-
CC      := $(CROSS)gcc
ESPTOOL ?= esptool
-include config.mk
.DEFAULT_GOAL := all

# The ESP32-C3's CPU is RV32IMC with Zicsr: c adds the 16-bit compressed
# instructions, and zicsr the CSR instructions (csrr, csrw) start.s uses.
ARCH    := -march=rv32imc_zicsr -mabi=ilp32
OPT     ?= -O2
CFLAGS  := $(ARCH) $(OPT) -g -std=c17 -Wall -Wextra -ffreestanding
LDFLAGS := $(ARCH) -nostdlib -T ram.ld
LDLIBS  := -lgcc

# The host tests run on this computer, with the sanitizers, and are stopped
# if they run longer than TIMEOUT (a loop that never ends fails, not hangs).
HOSTCC     ?= gcc
HOSTCFLAGS := -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -fno-sanitize-recover=undefined
TIMEOUT    ?= timeout 10

# The program: PROG.bin, built from these objects: start.o first, then the
# others in name order.
PROG    := game
OBJS    := start.o board.o debounce.o frame.o game.o i2c0.o main.o play.o rand.o ring.o \
           score.o screen.o systimer.o uart0.o wdt.o
HEADERS := c3.h wdt.h uart0.h systimer.h rand.h game.h debounce.h score.h frame.h ring.h \
           i2c0.h screen.h board.h play.h

all: $(PROG).bin

%.o: %.s
	$(CC) $(ARCH) -c $< -o $@

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

$(PROG).elf: $(OBJS) ram.ld
	$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

# The image the ROM bootloader loads: a header, then each part of the
# program with the address it goes to, then a checksum and a SHA-256.
$(PROG).bin: $(PROG).elf
	$(ESPTOOL) --chip esp32c3 elf2image -o $@ $<

tests/test_game: tests/test_game.c game.c rand.c game.h rand.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_game.c game.c rand.c -o $@

tests/test_debounce: tests/test_debounce.c debounce.c debounce.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_debounce.c debounce.c -o $@

tests/test_score: tests/test_score.c score.c frame.c game.c rand.c score.h frame.h game.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_score.c score.c frame.c game.c rand.c -o $@

tests/test_play: tests/test_play.c play.c game.c rand.c score.c play.h game.h score.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_play.c play.c game.c rand.c score.c -o $@

test-game: tests/test_game
	@$(TIMEOUT) ./tests/test_game

test-debounce: tests/test_debounce
	@$(TIMEOUT) ./tests/test_debounce

test-score: tests/test_score
	@$(TIMEOUT) ./tests/test_score

test-play: tests/test_play
	@$(TIMEOUT) ./tests/test_play

# Compiled, never run: -Werror turns any warning into a failure.
CHECK_HEADERS = if $(CC) $(CFLAGS) -Werror -c tests/headers.c -o /dev/null; then \
	  echo "PASS  headers: c3.h and the lab's headers compile together for the chip"; \
	else echo "FAIL  headers: the headers do not compile together"; false; fi

test-headers:
	@$(CHECK_HEADERS)

test: tests/test_game tests/test_debounce tests/test_score tests/test_play
	@$(TIMEOUT) ./tests/test_game; g=$$?; $(TIMEOUT) ./tests/test_debounce; d=$$?; \
	  $(TIMEOUT) ./tests/test_score; s=$$?; $(TIMEOUT) ./tests/test_play; p=$$?; $(CHECK_HEADERS); h=$$?; \
	  if [ $$g -eq 0 ] && [ $$d -eq 0 ] && [ $$s -eq 0 ] && [ $$p -eq 0 ] && [ $$h -eq 0 ]; then \
	    echo "reaction-game-project: all tests pass."; else exit 1; fi

clean:
	rm -f *.o *.elf *.bin tests/test_game tests/test_debounce tests/test_score tests/test_play

.PHONY: all test test-game test-debounce test-score test-play test-headers clean
.SECONDARY:
