/* pins.h: the values a pin's routing registers get (pins.c). Pure logic:
 * no registers, so tests/test_pins.c runs it on your own computer.
 * The fields are ESP-IDF's (io_mux_reg.h, gpio_reg.h), as in c3.h. */
#ifndef PINS_H
#define PINS_H

#include <stdint.h>

/* One more GPIO matrix signal index beside c3.h's: UART0's transmit line
 * (ESP-IDF gpio_sig_map.h, U0TXD_OUT_IDX). */
#define SIG_U0TXD 6u

/* The value for IO_MUX(n): the function `func` (0-7) in bits 14:12
 * (MCU_SEL), the drive strength `drv` (0-3) in bits 11:10 (FUN_DRV), and a
 * 1 in bit 9 (FUN_IE, input enable), bit 8 (FUN_PU, pull-up) and bit 7
 * (FUN_PD, pull-down) when ie, pu and pd are not 0. Every other bit is 0. */
uint32_t iomux_value(unsigned func, unsigned drv, int ie, int pu, int pd);

/* The value for GPIO_FUNC_OUT_SEL(n): the signal index (0-255) in bits 7:0
 * (OUT_SEL), and a 1 in bit 9 (OEN_SEL) when oen_sel is not 0. */
uint32_t out_sel_value(unsigned signal, int oen_sel);

#endif
