# Makefile for Part 31: registers, the Rust way (esp-hal and the esp32c3 PAC).
#
# cargo builds the programs in src/bin/ for the ESP32-C3 (the target
# riscv32imc-unknown-none-elf, set in .cargo/config.toml), and espflash
# turns each ELF file into an app image for the Wokwi web simulator:
#   blink.bin        checkpoints 1-3: the LEDs, the button and the MPU-6050
#   three-ways.bin   checkpoint 4: one output bit set three ways
# Upload an image in the Wokwi editor with this folder's diagram.json.
#
#   make           build both programs (cargo build --release) and their images
#   make dump      disassemble three-ways' hal_on, pac_on and raw_on
#   make test      the checks (tests/check.sh)
#   make clean
#
# Cargo.lock is committed and --locked keeps it: the crate versions are the
# ones the course tested.

CROSS  ?= riscv64-unknown-elf-
OUT    := target/riscv32imc-unknown-none-elf/release
.DEFAULT_GOAL := all

all: blink.bin three-ways.bin

# cargo decides for itself what to rebuild, so make always asks it.
build:
	+cargo build --release --locked

%.bin: build
	espflash save-image --chip esp32c3 $(OUT)/$* $@

dump: build
	@CROSS='$(CROSS)' bash tests/disasm.sh $(OUT)/three-ways three_ways::hal_on three_ways::pac_on three_ways::raw_on

test: blink.bin three-ways.bin
	@CROSS='$(CROSS)' timeout 600 bash tests/check.sh

clean:
	+cargo clean
	rm -f blink.bin three-ways.bin

.PHONY: all build dump test clean
