# Makefile for labs/chip-boot (Part 30): read a firmware image, and a
# watchdog we arm ourselves.
#
# watchdog.c is cross-compiled for the ESP32-C3 (RV32IMC with Zicsr) with
# the course's RISC-V gcc, linked with start.s and ram.ld, and turned into
# an image the chip's ROM bootloader loads with `esptool elf2image`. The
# image runs on Wokwi (diagram.json, with "firmwareOffset": "0") or on a
# real board: nothing here runs it.
#
# image.c runs on this computer: it reads such an image.
#
#   make                  build watchdog.bin
#   make direct           link the same program for direct boot (direct.ld),
#                         to compare with objdump -h; no image is made
#   make test-image       image.c against tests/tiny.bin and other images
#   make test-info        ./imginfo and esptool image_info on watchdog.bin
#   make test-headers     the headers compile together for the chip
#   make test             all three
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
# others in name order, as the course's own copy of this firmware is built,
# so the same sources give the same image.
PROG    := watchdog
OBJS    := start.o systimer.o uart0.o watchdog.o wdt.o
HEADERS := c3.h wdt.h uart0.h systimer.h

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

# The same objects, laid out for direct boot: code and constants stay in
# flash, .data is copied to RAM by start.s.
$(PROG)-direct.elf: $(OBJS) direct.ld
	$(CC) $(ARCH) -nostdlib -T direct.ld $(OBJS) $(LDLIBS) -o $@

direct: $(PROG)-direct.elf

tests/test_image: tests/test_image.c image.c image.h
	$(HOSTCC) $(HOSTCFLAGS) tests/test_image.c image.c -o $@

imginfo: imginfo.c image.c image.h
	$(HOSTCC) $(HOSTCFLAGS) imginfo.c image.c -o $@

test-image: tests/test_image
	@$(TIMEOUT) ./tests/test_image

test-info: imginfo $(PROG).bin
	@$(TIMEOUT) sh tests/check-info.sh $(PROG).bin

# Compiled, never run: -Werror turns any warning into a failure.
CHECK_HEADERS = if $(CC) $(CFLAGS) -Werror -c tests/headers.c -o /dev/null; then \
	  echo "PASS  headers: c3.h and the shared headers compile together for the chip"; \
	else echo "FAIL  headers: the headers do not compile together"; false; fi

test-headers:
	@$(CHECK_HEADERS)

test: tests/test_image imginfo $(PROG).bin
	@$(TIMEOUT) ./tests/test_image; a=$$?; \
	  $(TIMEOUT) sh tests/check-info.sh $(PROG).bin; b=$$?; \
	  $(CHECK_HEADERS); h=$$?; \
	  if [ $$a -eq 0 ] && [ $$b -eq 0 ] && [ $$h -eq 0 ]; then echo "chip-boot: all tests pass."; else exit 1; fi

clean:
	rm -f *.o *.elf *.bin imginfo tests/test_image

.PHONY: all direct test test-image test-info test-headers clean
.SECONDARY:
