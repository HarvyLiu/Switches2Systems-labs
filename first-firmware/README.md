# first-firmware: your first firmware on the ESP32-C3 (Part 30)

Route two signals to pins through the ESP32-C3's GPIO matrix and IO MUX,
build a firmware image, and run it on the Wokwi simulator: the LED on
GPIO3 blinks once a second, timed by the SYSTIMER, and UART0's transmit
signal comes out on GPIO7 as well as on the board's TX pin.

| Step | You change | Check with |
|---|---|---|
| 1 | `pins.c`: `iomux_value()` | `make test-pins` |
| 2 | `pins.c`: `out_sel_value()` | `make test-pins` |
| 3 | `route.c`: `pin_output()` | `make test-route` |
| 4 | `route.c`: `route_pins()` sends UART0's TX to GPIO7 too | `make test-route`, then Wokwi |

Each file says what to do in a comment that starts with `TODO`.

## What is here

- `c3.h`: the chip's registers as C names, from Espressif's ESP-IDF headers.
- `pins.h`, `pins.c`: the values for a pin's IO MUX and GPIO matrix
  registers. Pure logic, with no registers, so `make test` runs it on your
  own computer.
- `route.h`, `route.c`: the register writes that send a signal to a pin.
- `blink.c`: `main`. It turns the watchdogs off, routes the pins, prints
  hello and the routing registers, then switches the LED every 500 ms.
- `start.s`, `ram.ld`, `wdt.c`, `uart0.c`, `systimer.c`: the course's
  startup code, linker script, watchdogs, UART0 printing and SYSTIMER time.
- `diagram.json`: the Wokwi circuit: the ESP32-C3 DevKitM-1, the LED on
  GPIO3 through 220 ohm to GND, and a logic analyzer with D0 named `LED`
  (GPIO3) and D1 named `TX7` (GPIO7).
- `tests/test_pins.c`, `tests/test_route.c`: the tests, built for your own
  computer with the sanitizers. `tests/headers.c` is compiled for the chip,
  never run.

## The commands

```
make                  build blink.elf, then blink.bin with esptool
make test             the tests: test-pins, test-route and test-headers
make clean            remove everything make built
```

## Run it on Wokwi

1. Open https://wokwi.com/projects/new/esp32-c3 in a new tab.
2. Replace the text of `diagram.json` there with this folder's `diagram.json`.
3. Press F1, choose "Upload Firmware and Start Simulation...", and pick `blink.bin`.

Stop the simulation to get `wokwi-logic.vcd`, the logic analyzer's
recording: open it in the waveform viewer on the course page. Wokwi is
not the chip: time with the SYSTIMER, as `blink.c` does, never with a
delay loop.
