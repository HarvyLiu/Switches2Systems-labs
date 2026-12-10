/* bbpins.h: the two GPIO pins bb.c works on the chip (bbpins.c). */
#ifndef BBPINS_H
#define BBPINS_H

#include "bb.h"

#define BB_SDA_PIN 4
#define BB_SCL_PIN 5

/* Make GPIO4 and GPIO5 plain GPIOs with the internal pull-up and their
 * output off (let go), so both lines read 1. Call it before using bb_gpio. */
void bb_pins_init(void);

/* The four functions of bb.h on GPIO4 (SDA) and GPIO5 (SCL). */
extern const struct bb_lines bb_gpio;

#endif
