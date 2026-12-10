# Makefile for the traits lab (image filters in Rust).
#
#   make         build the library and the filter program: target/debug/pixels
#   make test    build the checks, then run them for at most 60 seconds
#   make clean   remove everything cargo built (Cargo.lock stays)
#
# The + in front of each cargo line lets cargo share make's jobs (make -j).

all:
	+cargo build

# Build the checks first (no time limit), then run them for at most 60 s.
test:
	+cargo test --no-run
	+timeout 60 cargo test

clean:
	+cargo clean

.PHONY: all test clean
