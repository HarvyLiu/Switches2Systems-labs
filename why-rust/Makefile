# Makefile for the why-rust lab: the C bugs of Parts 14 and 23, in Rust.
#
#   make         build the crate's helper library (cargo build)
#   make test    build the tests, then run them for at most 60 seconds:
#                each test builds one example and runs it
#   make clean   remove everything cargo built (Cargo.lock stays: it is committed)
#
# The + in front of each cargo line lets cargo share make's jobs (make -j)
# instead of warning that it cannot reach make's jobserver.

all:
	+cargo build

# Build the tests first (no time limit), then run them for at most 60 s.
test:
	+cargo test --no-run
	+timeout 60 cargo test

clean:
	+cargo clean

.PHONY: all test clean
