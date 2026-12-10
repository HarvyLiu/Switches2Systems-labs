# uart: a polled UART driver and an echo program (Part 29)

A driver for the serial port of the course's simulated board, and a
program that uses it: it says `ready`, then sends back every byte the
terminal sends it. The UART keeps a subset of the 16550's registers;
the board's terminal listens at 115200 baud, 8N1.

You run the program in the browser, in BoardRunner on the course page.
Nothing here runs it: `make test` checks the pure logic on your own
computer and looks at what gcc made of the driver's waiting loops.

| Step | You change | Check with |
|---|---|---|
| 1 | `frame.c`: write `frame_bits()` | `make test-frame` |
| 2 | `frame.c`: write `divisor_for()` | `make test-frame` |
| 3 | `uart.c`: write `uart_init()` | **Check** on the course page |
| 4 | `uart.c`: write `uart_putc()` | `make asm`, `make test-poll` |
| 5 | `uart.c`: write `uart_getc()` | `make asm`, `make test-poll` |
| 6 | nothing: build the images and run them | `make`, then **Check** on the course page |

Each file says what to do in a comment that starts with `TODO`.

## What is here

- `echo.c`: `main`. It sets the UART to 115200 8N1, prints `ready`, then
  sends back every byte forever: Enter comes back as a new line, and a
  byte that arrived with a framing error comes back as `?`.
- `frame.h`, `frame.c`: `frame_bits()`, the 10 bits of one 8N1 frame,
  and `divisor_for()`, the divisor for a baud rate.
- `uart.h`, `uart.c`: `uart_init()`, `uart_putc()`, `uart_puts()` and
  `uart_getc()`.
- `board.h`: the board timer and UART registers (the course's register
  map, with the 16550's names).
- `link.ld`, `start.s`: the finished ones from Part 17.
- `tests/test_frame.c`: tests for `frame.c`, built for this computer with
  the sanitizers. `tests/check-poll.sh`: the check on `uart_putc()` and
  `uart_getc()` at -O2. `tests/headers.c`: the headers compiled together.
  `tools/showfunc.awk`: prints one function from a `.s` file.

## The flags

The program is built with the Part 17 flags, `-march=rv32im_zicsr
-mabi=ilp32 -O2 -ffreestanding -nostdlib`, and `link.ld`. `make` writes
`echo.text.bin` and `echo.data.bin`: open both in BoardRunner.
