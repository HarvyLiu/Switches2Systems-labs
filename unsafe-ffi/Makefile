# Makefile for the unsafe-ffi lab.
#
#   make         build the library (cargo build; build.rs compiles c/vec.c)
#   make test    build the checks, then run them for at most 60 seconds
#   make miri    run checkpoint 4's checks under Miri (the pinned nightly)
#   make clean   remove everything cargo built (Cargo.lock stays)
#
# The + in front of each cargo line lets cargo share make's jobs (make -j).

all:
	+cargo build

# Build the checks first (no time limit), then run them for at most 60 s.
test:
	+cargo test --no-run
	+timeout 60 cargo test

# Miri cannot run C code, so this runs only the tests whose names start
# with cp4 (pure Rust).
miri:
	+timeout 120 cargo +nightly-2026-11-26 miri test --test checkpoints cp4

clean:
	+cargo clean

.PHONY: all test miri clean
