# Makefile for the rust-basics lab: your first cargo package.
# make runs cargo for you, so you can also type the cargo commands yourself:
#
#   make         build the program (cargo build)
#   make test    build the tests, then run them for at most 60 seconds
#                (cargo test)
#   make clean   remove everything cargo built in target/ (cargo clean)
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
