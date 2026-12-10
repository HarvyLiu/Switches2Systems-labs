# Makefile for Part 31's project: the reaction game in Rust.
#
# cargo builds src/main.rs for the ESP32-C3 (the target
# riscv32imc-unknown-none-elf, set in .cargo/config.toml), and espflash
# turns the ELF file into an app image, game.bin, for the Wokwi web
# simulator: upload it in the Wokwi editor with this folder's diagram.json.
# The checks of pin/ and logic/ run on this computer (x86-64), and again
# under Miri.
#
#   make           build the game (cargo build --release) and game.bin
#   make test      the checks (tests/check.sh)
#   make clean
#
# Cargo.lock is committed and --locked keeps it: the crate versions are the
# ones the course tested.

OUT    := target/riscv32imc-unknown-none-elf/release
.DEFAULT_GOAL := all

all: game.bin

# cargo decides for itself what to rebuild, so make always asks it.
build:
	+cargo build --release --locked

game.bin: build
	espflash save-image --chip esp32c3 $(OUT)/game $@

# tests/check.sh builds what it needs itself (the starter's checks fail
# before the game is worth building).
test:
	@timeout 900 bash tests/check.sh

clean:
	+cargo clean
	rm -f game.bin

.PHONY: all build test clean
