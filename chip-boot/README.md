# chip-boot: read a firmware image, and a watchdog we arm ourselves (Part 30)

The ESP32-C3's ROM bootloader loads an image that `esptool elf2image`
makes: a header, then segments (each one a load address, a length and the
bytes), then a checksum. In this lab you read such an image in C, on your
own computer, and check what you find against `esptool image_info`. The
image you read is `watchdog.bin`, a program that arms a watchdog, feeds it
for a while, and then lets it reset the chip; you run it on Wokwi.

| Step | You change | Check with |
|---|---|---|
| 1 | `image.c`: write `le32()` and `image_header()` | `make test-image` (the `header` lines) |
| 2 | `image.c`: write `image_segments()` | `make test-image` (the `segments` lines) |
| 3 | `image.c`: write `image_checksum()` | `make test-image` (the `checksum` and `parse` lines) |
| 4 | nothing: compare with esptool | `make test-info`, or `./imginfo watchdog.bin` and `esptool --chip esp32c3 image_info watchdog.bin` |
| 5 | nothing: run `watchdog.bin` on Wokwi with `diagram.json` | the serial monitor |

Each function in `image.c` says what to do in a comment that starts with
`TODO`. `image.h` describes the image format. `make test` runs all the
checks; it needs esptool (`install-esp.sh`).

## What is here

- `image.h`, `image.c`: the image reader (yours to finish).
- `imginfo.c`: prints what `image.c` found, in esptool's words.
- `watchdog.c`: the program on the chip. It prints the reset cause, arms
  MWDT0 for 1 s, feeds it every 250 ms until 1500 ms, then stops feeding
  and prints a line every 100 ms until the watchdog resets the chip.
- `c3.h`: the chip's registers, with the three MWDT0 timing settings this
  lab adds (`TIMG0_WDTCONFIG1`, `TIMG0_WDTCONFIG2` and the stage-0 action).
- `start.s`, `ram.ld`, `wdt.c`, `uart0.c`, `systimer.c` and their headers:
  the shared Part 30 files. `ram.ld` puts everything in RAM, for the ROM
  to copy there. `direct.ld` is the direct-boot layout, for `make direct`
  and `objdump -h` only: this lab does not run it.
- `diagram.json`: the Wokwi board, with `"firmwareOffset": "0"` (the ROM
  loads our image) and the serial monitor.
- `tests/test_image.c`: tests for `image.c` with the sanitizers.
  `tests/tiny.bin` is a small image esptool made from `tests/tiny.s`.
  `tests/check-info.sh` compares `./imginfo` with `esptool image_info`.
  `tests/headers.c`: the headers compiled together.

## Run it on Wokwi

Open https://wokwi.com/projects/new/esp32-c3 in a new tab, replace
`diagram.json` with this lab's, press F1, choose "Upload Firmware and Start
Simulation…" and pick `watchdog.bin`.

Wokwi is not the chip: its boot-time watchdogs never fire, so a program
that forgets `watchdogs_off()` still runs there. A real ESP32-C3 resets.
Nothing in this lab was run on a real chip.
