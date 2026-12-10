# reaction-game-project: a reaction-time game on the ESP32-C3 (Part 30)

Press the button: the red LED lights for a random 1 to 3 seconds, then
the green one. Press again as fast as you can. The time from green to
your press goes out on the UART and onto a small SSD1306 display over
I2C, with your best time so far. Press while the LED is still red and it
is "too soon"; wait a whole second after green and it is "too slow".

Nothing in the main loop waits. Three interrupts, routed by the chip's
interrupt matrix, feed it: the button's edges (debounced), a 10 ms tick
from the SYSTIMER, and the bytes you type in the terminal (into Part 19's
ring buffer). The random wait comes from snake-project's `course_rand`,
seeded with the time of your first press. The watchdog MWDT0 resets the
chip if the main loop stops feeding it for 2 s: type `h` to stop the
main loop on purpose and watch it happen.

The game's rules, the pins and the screen are the course's own design.

| Checkpoint | You write | Check with |
|---|---|---|
| 1 | `game.c`: `game_press()`, `game_tick()` and `game_leds()` | `make test-game` |
| 2 | `debounce.c`: the burst's first edge in `debounce_edge()` | `make test-debounce` |
| 3 | `score.c`: `add_dec()` and `score_line()` | `make test-score` |
| 4 | `play.c`: feed the watchdog, and take the press with interrupts off | `make test-play` |
| end | nothing: build `game.bin` and play it on Wokwi | `make`, then Wokwi |

Each place to write says what to do in a comment that starts with
`TODO`. `make test` runs all four checks and the header check on your own
computer; nothing here runs the program on the chip.

## What is here

- `main.c`: the interrupt handler and `main`, finished.
- `play.h`, `play.c`: one pass of the main loop, `play_step()`.
- `game.h`, `game.c`: the game's four states, IDLE, WAIT, GO and SHOW.
- `debounce.h`, `debounce.c`: crossing-project's quiet-time rule, plus
  the time each press began.
- `score.h`, `score.c`: one line of the score log.
- `rand.h`, `rand.c`: snake-project's `course_rand`, unchanged.
- `ring.h`, `ring.c`: Part 19's ring buffer, finished.
- `frame.h`, `frame.c`: the picture for the display (1024 bytes) and the
  course's small font, finished.
- `screen.h`, `screen.c`: the SSD1306 at address 0x3C, set up and
  drawn over I2C0. `i2c0.h`, `i2c0.c`: the I2C controller (the i2c lab's,
  writes only).
- `board.h`, `board.c`: the pins, the interrupt matrix, the 10 ms tick,
  `now_ms()`, the LEDs and MWDT0.
- `c3.h`: the registers this lab uses. `start.s`, `ram.ld`, `wdt.c`,
  `uart0.c` and `systimer.c`: the Part 30 startup, watchdogs, printing
  and time.
- `diagram.json`: the Wokwi diagram (the course's design): the
  ESP32-C3 DevKitM-1 with `"firmwareOffset": "0"`, the button from GPIO1
  to ground (key `1` on your keyboard presses it), the red LED on GPIO3
  and the green LED on GPIO8 (each through 220 ohm), the SSD1306 on GPIO4
  (SDA) and GPIO5 (SCL), and a logic analyzer on GPIO1, GPIO3 and GPIO8
  (channels `BTN`, `WAIT` and `GO`).
- `tests/`: `test_game.c`, `test_debounce.c`, `test_score.c` and
  `test_play.c`, built for this computer with the sanitizers (`test_play.c`
  gives stand-ins for the chip's functions); `headers.c`, the headers
  compiled together for the chip.

## Run it on Wokwi

Open https://wokwi.com/projects/new/esp32-c3, replace `diagram.json` with
this lab's, press F1, choose "Upload Firmware and Start Simulation…" and
pick `game.bin`. Click the button (or press `1`), and type in the serial
monitor. Stop the simulation to get the logic analyzer's
`wokwi-logic.vcd`. Times in Wokwi are simulated time, and its button
bounces the way Wokwi models it; nothing here ran on a real chip.
