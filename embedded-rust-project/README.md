# embedded-rust-project: the reaction game in Rust (Part 31)

Part 30's reaction game, rules and wiring unchanged, written again in Rust.
Two things are new. The course's own pin type, `Pin<MODE>`, carries its
mode in its type, so the compiler refuses an output call on an input pin
(typestate). And the 1 ms timer interrupt shares the button with `main()`
through a `critical_section::Mutex`, so the compiler refuses shared data
touched outside a critical section.

| Checkpoint | You change | Check with |
|---|---|---|
| 1 | `pin/src/lib.rs`: `Pin::new()`, and each method in the `impl` block of the mode it belongs to | `make test` |
| 2 | `pin/src/lib.rs`: `OutputPin` only for `Pin<Output>`, `InputPin` only for `Pin<Input>` | `make test` |
| 3 | `logic/src/game.rs`: `Game::press()`, `Game::tick()`, `Game::lights()` | `make test` |
| 4 | `logic/src/shared.rs`: `shared::tick()` and `shared::take()` | `make test` |
| end | nothing: play `game.bin` on Wokwi | the serial monitor |

Each one is a `todo!()` with a comment that starts with `TODO`.

## What is here

- `src/main.rs`: the game on the chip (given). The red LED and the button
  are course pins, the green LED is esp-hal's `Output`; a 1 ms TIMG0 timer
  interrupt runs `shared::tick()`; `main()` runs the game and feeds TIMG1's
  watchdog.
- `pin/`: the course pin (checkpoints 1 and 2). `pin/src/regs.rs` (given)
  holds its register writes; on this computer it writes down each call
  instead, so `pin/tests/` can check what a pin did.
- `logic/`: the game without its chip. `rand.rs` and `debounce.rs` are
  Part 30's, in Rust (given); `game.rs` (checkpoint 3) and `shared.rs`
  (checkpoint 4) are yours. `logic/tests/` checks them with Part 30's
  numbers, a fake button and the critical-section crate's `std` lock.
- `tests/fail/`: seven programs that must not compile.
- `tests/check.sh`: the checks (`make test`), also under Miri.
- `diagram.json`: the board for Wokwi: a button on GPIO1 (to GND), a red
  LED on GPIO3, a green LED on GPIO8, and a logic analyzer on the three
  (BTN, WAIT, GO). No `firmwareOffset`: Wokwi puts its own bootloader in
  front of the app image that espflash makes.
- `Cargo.toml`, `Cargo.lock`, `rust-toolchain.toml`, `.cargo/config.toml`:
  the crates (pinned), Rust 1.100.1 with the `riscv32imc-unknown-none-elf`
  target, and the build settings.

## The commands

    make           # build the game and game.bin
    make test      # the checks
    make clean

Then open a new ESP32-C3 project in the Wokwi editor, paste
`diagram.json` into its diagram tab, upload `game.bin` (press F1, then
"Upload Firmware and Start Simulation"), and press the button.
