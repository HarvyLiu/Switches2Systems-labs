# pwm: a PWM signal from the LEDC, and a fade (Part 30)

The ESP32-C3's LED PWM controller (LEDC) switches a pin on and off by
itself: a timer counts from 0 to 2^bits - 1 over and over, and a channel
drives the pin high at the start of each count and low when the count
reaches the duty. You work out the numbers: the timer's divider (a
fixed-point number with 8 fraction bits), the duty in counter ticks, the
two register values, and the steps of a fade. `pwm.c` (given) writes them
into the LEDC; `fade.c` (given) fades the LED on GPIO3 up and down.

| Step | You change | Check with |
|---|---|---|
| 1 | `pwm_math.c`: write `ledc_div_field()` | `make test` |
| 2 | `pwm_math.c`: write `ledc_duty_ticks()` | `make test` |
| 3 | `pwm_math.c`: write `ledc_timer_conf()` and `ledc_duty_reg()` | `make test` |
| 4 | `pwm_math.c`: write `fade_step()` | `make test` |
| 5 | nothing: build `fade.bin` and run it on Wokwi | `make`, then Wokwi |

Each function says what to do in a comment that starts with `TODO`.
`make test` checks the pure logic on your own computer; nothing here runs
the program on the chip.

## What is here

- `fade.c`: `main`. It starts a 1 kHz PWM signal with a 10-bit counter on
  GPIO3, prints the divider field and `LEDC_TIMER0_CONF`, then fades: the
  duty goes from 0 to 1024 ticks in steps of 128 and back down, one step
  every 100 ms, with a line per step, forever.
- `pwm_math.h`, `pwm_math.c`: the divider field, the duty in ticks, the
  two register values and the fade's steps.
- `pwm.h`, `pwm.c`: LEDC timer 0 from the 40 MHz XTAL clock, and channel 0
  on one pin through the GPIO matrix.
- `c3.h`: the registers this lab uses. `start.s`, `ram.ld`, `wdt.c`,
  `uart0.c` and `systimer.c`: the Part 30 startup, watchdogs, printing and
  time.
- `diagram.json`: the Wokwi diagram (the course's design): the ESP32-C3
  DevKitM-1 with `"firmwareOffset": "0"`, a red LED and a 220 ohm resistor
  on GPIO3, and a logic analyzer on GPIO3 (channel `PWM`).
- `tests/test_pwm.c`: tests for `pwm_math.c`, built for this computer with
  the sanitizers. `tests/headers.c`: the headers compiled together for the
  chip.

## Run it on Wokwi

Open https://wokwi.com/projects/new/esp32-c3, replace `diagram.json` with
this lab's, press F1, choose "Upload Firmware and Start Simulation…" and
pick `fade.bin`. Stop the simulation to get the logic analyzer's
`wokwi-logic.vcd`.
