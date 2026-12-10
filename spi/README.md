# spi: a microSD card over SPI (Part 30)

The ESP32-C3's SPI controller GP-SPI2 talks to a microSD card. SPI has a
clock line (SCK) the controller drives, a line out (MOSI), a line in
(MISO) and a chip select line (CS) per device: every byte the controller
clocks out brings one byte in. After power-up the card needs at least 74
clocks with CS high; it enters SPI mode when it gets CMD0 with CS low.
Each command is 6
bytes that end in a CRC7, a 7-bit check value of the first five.

The bus roles are controller and device. The ESP32-C3's register names
say master and slave (`SLAVE_MODE`, `MS_DLEN`).

| Step | You change | Check with |
|---|---|---|
| 1 | `spibits.c`: write `spi_pack()` and `spi_unpack()` | `make test` |
| 2 | `sd.c`: write `crc7()` | `make test` |
| 3 | `sd.c`: write `sd_cmd()` | `make test` |
| 4 | `sd.c`: write `sd_find_r1()` | `make test` |
| 5 | nothing: build `sdcard.bin` and run it on Wokwi | `make`, then Wokwi |

Each function says what to do in a comment that starts with `TODO`.
`make test` checks the pure logic on your own computer; nothing here runs
the program on the chip.

## What is here

- `sdcard.c`: `main`. It sends 80 clocks with CS high, then CMD0, CMD8,
  CMD58, ACMD41 (CMD55 then CMD41) until the card is ready, CMD58 again,
  and CMD17 to read block 0, printing what went out and what came back.
- `spibits.h`, `spibits.c`: the bytes of one transaction in GP-SPI2's
  sixteen 32-bit buffers W0-W15, and back.
- `spi2.h`, `spi2.c`: GP-SPI2 at 400 kHz in mode 0, one transaction of 1
  to 64 bytes, and chip select by hand on GPIO10.
- `sd.h`, `sd.c`: the CRC7, the 6-byte command frame, and finding the
  card's reply (R1) in the bytes that came back.
- `c3.h`: the registers this lab uses. `start.s`, `ram.ld`, `wdt.c`,
  `uart0.c` and `systimer.c`: the Part 30 startup, watchdogs, printing and
  time.
- `diagram.json`: the Wokwi diagram (the course's design): the ESP32-C3
  DevKitM-1 with `"firmwareOffset": "0"`, a microSD card on GPIO6 (SCK),
  GPIO7 (MOSI, the card's DI), GPIO2 (MISO, the card's DO) and GPIO10
  (CS), and a logic analyzer on the same four pins (channels `SCK`,
  `MOSI`, `MISO`, `CS`).
- `tests/test_spi.c`: tests for `spibits.c` and `sd.c`, built for this
  computer with the sanitizers. `tests/headers.c`: the headers compiled
  together for the chip.

## Run it on Wokwi

Open https://wokwi.com/projects/new/esp32-c3, replace `diagram.json` with
this lab's, press F1, choose "Upload Firmware and Start Simulation…" and
pick `sdcard.bin`. Stop the simulation to get the logic analyzer's
`wokwi-logic.vcd`.
