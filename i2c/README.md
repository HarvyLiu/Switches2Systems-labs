# i2c: an I2C controller for the MPU-6050 (Part 30)

The ESP32-C3 talks to an MPU-6050 motion sensor over I2C: two
open-drain lines, SDA and SCL, with pull-ups. First by hand, moving the
two lines yourself ("bit-banging"), then with the chip's own I2C
controller, which runs a list of commands by itself. On top of that sits a
small driver: who are you (WHO_AM_I), wake up, and the accelerometer in
thousandths of a g.

The bus roles are controller and target (NXP UM10204, Rev. 7.0). The
ESP32-C3's register names say master and slave (`MS_MODE`).

| Step | You change | Check with |
|---|---|---|
| 1 | `i2cbits.c`: write `i2c_addr_byte()` | `make test` |
| 2 | `bb.c`: write `bb_write_byte()` | `make test` |
| 3 | `i2cbits.c`: write `i2c_cmd()` | `make test` |
| 4 | `i2cbits.c`: write `i2c_build_read()` | `make test` |
| 5 | `i2cbits.c`: write `be16()` | `make test` |
| 6 | `i2cbits.c`: write `accel_mg()` | `make test` |
| 7 | nothing: build `imu.bin` and run it on Wokwi | `make`, then Wokwi |

Each function says what to do in a comment that starts with `TODO`.
`make test` checks the pure logic on your own computer; nothing here runs
the program on the chip.

## What is here

- `imu.c`: `main`. It reads WHO_AM_I by hand (bit-banged), asks address
  0x50, where nobody answers; then it scans the bus with the I2C
  controller, reads WHO_AM_I and PWR_MGMT_1, wakes the sensor, and prints
  the accelerometer in mg about every 500 ms, forever.
- `i2cbits.h`, `i2cbits.c`: the address byte, a command word, the command
  list for a register read, a 16-bit two's complement number, and mg.
- `bb.h`, `bb.c`: I2C by hand through four functions (let SDA go or pull
  it low, the same for SCL, read SDA, wait half a clock period).
- `bbpins.h`, `bbpins.c`: those four functions on GPIO4 (SDA) and GPIO5
  (SCL).
- `i2c0.h`, `i2c0.c`: the I2C controller I2C0 at 100 kHz on the same
  pins.
- `mpu.h`, `mpu.c`: the MPU-6050 driver: `mpu_init()`, `mpu_who_am_i()`
  and `mpu_accel_mg()`.
- `c3.h`: the registers this lab uses. `start.s`, `ram.ld`, `wdt.c`,
  `uart0.c` and `systimer.c`: the Part 30 startup, watchdogs, printing and
  time.
- `diagram.json`: the Wokwi diagram (the course's design): the ESP32-C3
  DevKitM-1 with `"firmwareOffset": "0"`, an MPU-6050 on GPIO4 (SDA) and
  GPIO5 (SCL) with `accelX` 0.5 g and `accelY` -1 g, and a logic analyzer
  on the same two pins (channels `SDA` and `SCL`).
- `tests/test_i2c.c`: tests for `i2cbits.c` and `bb.c`, built for this
  computer with the sanitizers; `bb.c` runs against a simulated MPU-6050.
  `tests/headers.c`: the headers compiled together for the chip.

## Run it on Wokwi

Open https://wokwi.com/projects/new/esp32-c3, replace `diagram.json` with
this lab's, press F1, choose "Upload Firmware and Start Simulation…" and
pick `imu.bin`. Stop the simulation to get the logic analyzer's
`wokwi-logic.vcd`.
