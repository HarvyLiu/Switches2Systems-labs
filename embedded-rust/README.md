# embedded-rust: registers, the Rust way (Part 31)

In Part 30 you drove the ESP32-C3's pins from C, one register at a time.
Here you drive the same board from Rust, three ways: with esp-hal's drivers
(a HAL), with the esp32c3 peripheral access crate (a PAC), and with raw
volatile stores, as in Part 25. Then you write two small drivers against
embedded-hal's traits, so they work with any pin or I2C bus.

| Checkpoint | You change | Check with |
|---|---|---|
| 1 | `src/lib.rs`: `red_led()` and `button()`, with esp-hal | `make test`, then `blink.bin` on Wokwi |
| 2 | `src/lib.rs`: `green_setup()` and `green_set()`, with the PAC | `make test`, then `blink.bin` on Wokwi |
| 3 | `drivers/src/lib.rs`: `show()` and `who_am_i()` | `make test` |
| 4 | `src/bin/three-ways.rs`: `hal_on()`, `pac_on()` and `raw_on()` | `make dump`, `make test` |

Each one is a `todo!()` with a comment that starts with `TODO`.

## What is here

- `src/lib.rs`: what both programs share (checkpoints 1 and 2).
- `src/bin/blink.rs`: the red LED follows the button, the green LED blinks,
  and the MPU-6050's WHO_AM_I is read; it prints GPIO_OUT and GPIO_IN
  every 500 ms.
- `src/bin/three-ways.rs`: the LEDs turned on three ways (checkpoint 4).
- `drivers/`: a crate that knows only embedded-hal (checkpoint 3), and
  `drivers/tests/check.rs`, which runs its drivers on this computer with a
  fake pin and a fake I2C bus.
- `tests/fail/`: three programs that must not compile.
- `tests/check.sh`: the checks; `tests/disasm.sh`: the disassembly that
  `make dump` prints.
- `diagram.json`: the board for Wokwi: a button on GPIO1 (to GND), a red
  LED on GPIO3, a green LED on GPIO8, an MPU-6050 on GPIO4 (SDA) and GPIO5
  (SCL). It has no `firmwareOffset`: Wokwi puts its own bootloader in front
  of the app image that espflash makes.
- `Cargo.toml`, `Cargo.lock`, `rust-toolchain.toml`, `.cargo/config.toml`:
  the crates (pinned), Rust 1.100.1 with the `riscv32imc-unknown-none-elf`
  target, and the build settings.

## The commands

```
make                  build both programs (cargo build --release) and blink.bin, three-ways.bin
make dump             disassemble hal_on, pac_on and raw_on from three-ways
make test             the checks
make clean            remove what cargo built and the two images
```

To run a program, open a new ESP32-C3 project in the Wokwi editor, paste
`diagram.json` into its `diagram.json` tab, then press F1, choose "Upload
Firmware and Start Simulation..." and pick `blink.bin` (or `three-ways.bin`).
