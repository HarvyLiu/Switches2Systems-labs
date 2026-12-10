# Makefile for the capstone: your RISC-V emulator in Rust.
#
#   make                build the emulator (cargo build): target/debug/emu,
#                       and the C lab's checker program: target/compare
#   make check-decode   checkpoint 1: the disassembler (emu -d)
#   make check-execute  checkpoint 2: arithmetic, logic, shifts, branches
#                       and jumps
#   make check-devices  checkpoint 3: loads, stores, multiply and divide,
#                       the console, the screen, faults and EXIT
#   make sorts          checkpoint 4: the sort in assembly, C and Rust on
#                       your emulator, with their sizes
#   make test           cargo test (checkpoints 1 to 3), then the C lab's
#                       checker on every checkpoint, then make sorts
#   make clean          remove everything cargo and make built
#
# Checkpoints 1 to 3 run the C lab's own checker, check/run.sh in labs/emu,
# unchanged: from that folder, with EMU set to this emulator. So the test
# images, the expected results and the messages are the ones Part 16 used.
# The debug build has overflow checks on: a + that should have been a
# wrapping_add panics there, and the checker reports exit status 101.
#
# The + in front of each cargo line lets cargo share make's jobs (make -j).

# The C lab, labs/emu, next to this folder. (The course's own test of this
# lab runs a copy that is not next to labs/emu, so it also looks in
# /repo/labs/emu.)
EMU_LAB ?= $(firstword $(wildcard ../emu /repo/labs/emu) ../emu)
export EMU_LAB

EMU     := $(CURDIR)/target/debug/emu
COMPARE := $(CURDIR)/target/compare
CHECK    = cd $(EMU_LAB) && EMU=$(EMU) COMPARE=$(COMPARE) sh check/run.sh

all: target/compare
	+cargo build

target/compare: $(EMU_LAB)/check/compare.c
	mkdir -p target
	cc -std=c17 -Wall -Wextra -O2 -o $@ $<

check-decode: all
	@$(CHECK) decode

check-execute: all
	@$(CHECK) alu control

check-devices: all
	@$(CHECK) memory devices exit

sorts: all
	@sh sorts/run.sh $(EMU) $(EMU_LAB)

# Build the checks first (no time limit), then run them for at most 60 s.
test: all
	+cargo test --no-run
	+timeout 60 cargo test
	@$(CHECK) all
	@sh sorts/run.sh $(EMU) $(EMU_LAB)

clean:
	+cargo clean
	cd sorts/rust && cargo clean
	rm -rf sorts/out

.PHONY: all check-decode check-execute check-devices sorts test clean
