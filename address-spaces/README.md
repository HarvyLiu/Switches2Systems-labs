# Address Spaces: one global, two processes

The lab for "Address Spaces" (Part 22).

- `samevar.c`: a global `value`. After `fork`, the child stores 200 in it and
  prints its address; the parent waits for the child, then prints its own.
- `heapvar.c`: the same experiment with an `int` from `malloc`. The child's
  part is a `TODO`: that is Exercise 3.
- `make` builds both, `make test` builds them with AddressSanitizer and UBSan
  and runs `test.sh`. Until you do Exercise 3, `heapvar` fails.

The addresses change on every run, so the test never checks a number. It
compares the two addresses of one run, and checks that the child sees 200
while the parent still sees 100.
