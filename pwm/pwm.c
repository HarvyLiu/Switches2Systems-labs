/* pwm.c: LEDC timer 0 and channel 0 on one pin. The register values come
 * from pwm_math.c; the order of the writes follows the ESP32-C3 Technical
 * Reference Manual v1.4, chapter 32 (a new divider or duty takes effect
 * when its PARA_UP bit is set, at the counter's next overflow). */
#include "c3.h"
#include "pwm.h"
#include "pwm_math.h"

void pwm_set(uint32_t ticks) {
  LEDC_CH0_HPOINT = 0;                          /* high from the count of 0 ... */
  LEDC_CH0_DUTY = ledc_duty_reg(ticks);         /* ... low from the count of `ticks` */
  LEDC_CH0_CONF0 = LEDC_CH_SIG_OUT_EN | 0u;     /* drive the signal; TIMER_SEL = 0: timer 0 */
  LEDC_CH0_CONF1 = LEDC_CH_DUTY_START;
  LEDC_CH0_CONF0 |= LEDC_CH_PARA_UP;            /* take the new duty */
}

uint32_t pwm_init(uint32_t pin, uint32_t hz, uint32_t bits) {
  uint32_t field = ledc_div_field(LEDC_XTAL_HZ, hz, bits);
  if (field == 0) return 0;

  SYSTEM_PERIP_CLK_EN0 |= SYS_LEDC;             /* LEDC's clock is off at reset */
  SYSTEM_PERIP_RST_EN0 |= SYS_LEDC;
  SYSTEM_PERIP_RST_EN0 &= ~SYS_LEDC;
  LEDC_CONF = LEDC_CLK_EN | 3u;                 /* APB_CLK_SEL = 3: XTAL_CLK */

  LEDC_TIMER0_CONF = ledc_timer_conf(field, bits);
  LEDC_TIMER0_CONF |= LEDC_TIMER_PARA_UP;       /* take the divider and the resolution */
  LEDC_TIMER0_CONF |= LEDC_TIMER_RST;           /* the counter from 0 ... */
  LEDC_TIMER0_CONF &= ~LEDC_TIMER_RST;          /* ... and counting */

  pwm_set(0);                                   /* low until the program picks a duty */

  /* The pin: LEDC's channel 0 signal through the GPIO matrix
   * (first-firmware's pin_output). */
  /* With OEN_SEL set, Wokwi drives this pin inverted, although the TRM gives
   * no reason; GPIO_ENABLE still turns the pin on as an output. */
  GPIO_FUNC_OUT_SEL(pin) = SIG_LEDC_LS0;
  GPIO_ENABLE_W1TS = 1u << pin;
  IO_MUX(pin) = IOMUX_GPIO_FUNC | IOMUX_DRV2 | IOMUX_FUN_IE;
  return field;
}
