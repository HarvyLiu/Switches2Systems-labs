/* bbpins.c: bit-banged I2C's two lines on GPIO4 (SDA) and GPIO5 (SCL).
 *
 * Open drain by hand: the pin's output value stays 0 (GPIO_OUT), and we
 * switch its output on (the pin pulls the line low) or off (the pin lets
 * go and the pull-up makes the line 1). A target pulling the same line low
 * wins either way: the line is the AND of what everyone on it does.
 */
#include "c3.h"
#include "systimer.h"
#include "bbpins.h"

static void line(int pin, int level) {
  if (level) GPIO_ENABLE_W1TC = 1u << pin;   /* output off: let go */
  else GPIO_ENABLE_W1TS = 1u << pin;         /* output on: it drives 0, so low */
}

static void sda(int level) { line(BB_SDA_PIN, level); }
static void scl(int level) { line(BB_SCL_PIN, level); }
static int sda_in(void) { return (int)((GPIO_IN >> BB_SDA_PIN) & 1u); }
static void half(void) { delay_us(5); }      /* half of 10 us: about 100 kHz */

const struct bb_lines bb_gpio = { sda, scl, sda_in, half };

void bb_pins_init(void) {
  for (int pin = BB_SDA_PIN; pin <= BB_SCL_PIN; pin++) {
    IO_MUX(pin) = IOMUX_GPIO_FUNC | IOMUX_FUN_IE | IOMUX_FUN_PU;  /* GPIO, input on, pull-up on */
    GPIO_PIN(pin) &= ~(1u << 2);             /* PAD_DRIVER 0: we make open drain ourselves */
    GPIO_FUNC_OUT_SEL(pin) = OUT_SIMPLE;     /* the pin's output comes from GPIO_OUT */
    GPIO_OUT_W1TC = 1u << pin;               /* whenever the output is on, it is 0 */
    GPIO_ENABLE_W1TC = 1u << pin;            /* output off: let go */
  }
}
