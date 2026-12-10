# Makefile for labs/pwm: a PWM signal from the ESP32-C3's LEDC, and a fade.
#
# The program is cross-compiled for the ESP32-C3 (RV32IMC with Zicsr) with
# the course's RISC-V gcc, linked with start.s and ram.ld, and turned into
# an image the chip's ROM bootloader loads with `esptool elf2image`. The
# image runs on Wokwi (diagram.json, with "firmwareOffset": "0") or on a
# real board: nothing here runs it.
#
#   make                  build fade.bin
#   make test-pwm         pwm_math.c on your own computer, with the sanitizers
#   make test-headers     the headers compile together for the chip
#   make test             both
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
PROG    := fade
OBJS    := start.o fade.o pwm.o pwm_math.o systimer.o uart0.o wdt.o
HEADERS := c3.h wdt.h uart0.h systimer.h pwm.h pwm_math.h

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

tests/test_pwm: tests/test_pwm.c pwm_math.c pwm_math.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_pwm.c pwm_math.c -o $@

test-pwm: tests/test_pwm
	@$(TIMEOUT) ./tests/test_pwm

# Compiled, never run: -Werror turns any warning into a failure.
CHECK_HEADERS = if $(CC) $(CFLAGS) -Werror -c tests/headers.c -o /dev/null; then \
	  echo "PASS  headers: c3.h and the lab's headers compile together for the chip"; \
	else echo "FAIL  headers: the headers do not compile together"; false; fi

test-headers:
	@$(CHECK_HEADERS)

test: tests/test_pwm
	@$(TIMEOUT) ./tests/test_pwm; t=$$?; $(CHECK_HEADERS); h=$$?; \
	  if [ $$t -eq 0 ] && [ $$h -eq 0 ]; then echo "pwm: all tests pass. Now run fade.bin on Wokwi with diagram.json."; else exit 1; fi

clean:
	rm -f *.o *.elf *.bin tests/test_pwm

.PHONY: all test test-pwm test-headers clean
.SECONDARY:
