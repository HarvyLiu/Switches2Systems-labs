/* route.h: send a signal out on a pin (route.c). */
#ifndef ROUTE_H
#define ROUTE_H

#define LED_PIN 3   /* the LED (diagram.json: GPIO3 -> LED -> 220 ohm -> GND) */
#define TX7_PIN 7   /* a second pin for UART0's transmit signal */

/* Make GPIO `pin` an output that carries `signal`, a GPIO matrix output
 * signal index: OUT_SIMPLE (128) for GPIO_OUT's bit, or a peripheral's
 * signal such as SIG_U0TXD. */
void pin_output(unsigned pin, unsigned signal);

/* The program's pins: the LED on LED_PIN, and UART0's TX on TX7_PIN too. */
void route_pins(void);

#endif
