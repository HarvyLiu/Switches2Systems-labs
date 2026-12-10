# Makefile for the rust-integers lab.
# A cargo lab keeps the C labs' contract (docs/m8-design.md section 4):
#
#   make         build the crate (cargo build)
#   make test    build the tests, then run them for at most 60 seconds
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
