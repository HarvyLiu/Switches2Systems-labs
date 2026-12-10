/*
 * pins.h: one pin's bit in a register value (pins.c). Pure logic: these
 * functions never touch a register. They take the value you read, and give
 * back the value to write, so make test can try them on your own computer.
 *
 * pin is a pin number, 0-15: pin n is bit n of every GPIO register.
 * Each function changes that one bit and keeps every other bit as it was.
 */
#ifndef PINS_H
#define PINS_H

#include <stdint.h>

/* value with pin's bit set to 1 */
uint32_t with_pin_set(uint32_t value, unsigned pin);

/* value with pin's bit cleared to 0 */
uint32_t with_pin_cleared(uint32_t value, unsigned pin);

/* value with pin's bit flipped: 0 becomes 1 and 1 becomes 0 */
uint32_t with_pin_toggled(uint32_t value, unsigned pin);

#endif
