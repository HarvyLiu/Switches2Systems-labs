# interrupt-io: an interrupt-driven echo and press counter (Part 29)

The program sends back every byte the terminal types (an echo) and counts
presses of BTN0 on LEDs 0-7. Nothing polls: three interrupts feed it.

- **The UART** interrupts when a byte has arrived. The handler puts it in
  the ring buffer from Part 19 (`ring.c`), and `main` takes it out and
  sends it back.
- **The GPIO pins** interrupt on every edge of BTN0: the press, the release
  and every bounce. Each edge only says "the pin moved just now".
- **The timer** ticks every 10 ms. The tick reads BTN0 and lets the
  debounce filter (`debounce.c`) decide when a press has really happened:
  only after 10 ms with no edge.

Between interrupts, `main` sleeps in `wfi`. You run the program on the
course's simulated board in the browser (BoardRunner on the course page).
Nothing here runs it.

| Step | You change | Check with |
|---|---|---|
| 1 | `io.c`, `board_irq`: take each received byte from the UART (TODO 1) | `make`, then the course page's Check (rxInOrder) |
| 2 | `io.c`, `board_irq`: acknowledge BTN0's edge and tell the filter (TODO 2) | the Check (acknowledge) |
| 3 | `debounce.c`: the quiet time rule (TODO 3) | `make test` |
| 4 | `io.c`, `main`: close the gap before the `wfi` (TODO 4) | `make test`, `make asm` |
| 5 | nothing: build the images and run them | `make`, then every Check |

Each TODO is a comment in the file that says what to do.

## What is here

- `io.c`: `main`, the trap handler and the two device handlers.
- `debounce.h`, `debounce.c`: the debounce filter. Pure logic, with no
  registers, so it runs on your own computer too.
- `ring.h`, `ring.c`: Part 19's ring buffer, given complete.
- `uart.h`: the polled UART helpers from the uart chapter.
- `csr.h`: Part 19's CSR helpers, plus `irq_off()` and `irq_on()` and the
  timer's enable bit. `trap.s`: Part 19's trap entry. `board.h`: the
  board's registers. `link.ld`, `start.s`: the finished ones from Part 17.
- `tests/test_ring.c`, `tests/test_debounce.c`: tests for `ring.c` and
  `debounce.c`, built for this computer with the sanitizers.
  `tests/check-gap.sh`: checks, in gcc's -O2 output, that `main` switches
  interrupts off from its check to the `wfi`. `tools/showfunc.awk`: prints
  one function from a `.s` file.

## Make targets

- `make`: `io.text.bin` and `io.data.bin`, the two image files.
- `make asm`: `main` as gcc compiles it at -O2.
- `make test`: the ring tests, the debounce tests and the gap check.
- `make clean`.
