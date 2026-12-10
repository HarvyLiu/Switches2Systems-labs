# adc: read a potentiometer in millivolts (Part 30)

The ESP32-C3 reads the voltage on a potentiometer's wiper with its ADC
(analog-to-digital converter) and prints it four times a second, as a
12-bit code and in millivolts, using integer math only: no `float`.

| Step | You change | Check with |
|---|---|---|
| 1 | `adcmath.c`: write `adc_code_to_mv()` | `make test` |
| 2 | `adcmath.c`: write `divider_mv()` | `make test` |
| 3 | `adcmath.c`: write `adc_mv_to_code()` | `make test` |
| 4 | `adcmath.c`: write `adc_onetime()` | `make test` |
| 5 | `adcmath.c`: write `adc_average()` | `make test` |
| 6 | nothing: build `pot.bin` and run it on Wokwi, turning the knob | `make`, then Wokwi |

Each function says what to do in a comment that starts with `TODO`.
`make test` checks the pure logic on your own computer; nothing here runs
the program on the chip.

## What is here

- `pot.c`: `main`. Every 250 ms it takes 8 one-shot readings of GPIO0
  (ADC1 channel 0), prints their average as a code, the lowest and the
  highest of the 8, and the average in millivolts, forever.
- `adcmath.h`, `adcmath.c`: code to millivolts and back, a voltage
  divider, the value for the one-shot register, and an average.
- `adc.h`, `adc.c`: the ADC itself: `adc_init()` and `adc_read()`, the
  one-shot steps ESP-IDF takes (START held at 0 for 3 us, then set, then
  wait for DONE).
- `c3.h`: the registers. `start.s`, `ram.ld`, `wdt.c`, `uart0.c` and
  `systimer.c`: the Part 30 startup, watchdogs, printing and time.
- `diagram.json`: the Wokwi diagram (the course's design): the ESP32-C3
  DevKitM-1 with `"firmwareOffset": "0"` and a potentiometer with VCC on
  3V3, GND on GND and its wiper (SIG) on GPIO0.
- `tests/test_adc.c`: tests for `adcmath.c`, built for this computer
  with the sanitizers. `tests/headers.c`: the headers compiled together
  for the chip.

## What this lab leaves out

On a real chip, ESP-IDF calibrates the ADC for each attenuation before it
converts. This lab does not, because Wokwi does not model the analog side,
and Wokwi ignores the attenuation setting. This code ran only on Wokwi,
never on a real chip; for real hardware, use ESP-IDF's `adc_oneshot`
driver. `pot.c` calls code 4095 "3300 mV", the top of the pot: a course
convention for Wokwi.

## Run it on Wokwi

Open https://wokwi.com/projects/new/esp32-c3, replace `diagram.json` with
this lab's, press F1, choose "Upload Firmware and Start Simulation…" and
pick `pot.bin`. Turn the potentiometer's knob while it runs.
