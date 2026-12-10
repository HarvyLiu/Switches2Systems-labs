/* adc.c: one-shot readings from ADC1, the steps ESP-IDF v5.5.6 takes
 * (hal/adc_oneshot_hal.c and hal/esp32c3/include/hal/adc_ll.h), with the
 * registers of APB_SARADC (c3.h).
 *
 * Left out: on a real chip ESP-IDF first calibrates the ADC for each
 * attenuation, through an internal bus to the analog blocks. This lab does
 * not, because the Wokwi simulator has no analog side to calibrate. This
 * code ran only on Wokwi, never on a real chip; for real hardware, use
 * ESP-IDF's adc_oneshot driver.
 */
#include "c3.h"
#include "systimer.h"
#include "adcmath.h"
#include "adc.h"

#define ADC1_DONE (1u << 31)    /* INT_RAW and INT_CLR: ADC1_DONE */
#define START     (1u << 29)    /* ONETIME_SAMPLE: ONETIME_START */

void adc_init(void) {
  SYSTEM_PERIP_CLK_EN0 |= SYS_APB_SARADC;        /* clock on */
  SYSTEM_PERIP_RST_EN0 |= SYS_APB_SARADC;        /* reset it, then let it go */
  SYSTEM_PERIP_RST_EN0 &= ~SYS_APB_SARADC;
  /* The controller's clock: CLK_SEL 2, CLK_EN 1, DIV_NUM 15 (divide by 16). */
  SARADC_CLKM_CONF = (2u << 21) | (1u << 20) | 15u;
  /* XPD_SAR_FORCE 3 (powered on by software), SAR_CLK_DIV 1, SAR_CLK_GATED 1. */
  SARADC_CTRL = (SARADC_CTRL & ~((3u << 27) | (0xFFu << 7))) | (3u << 27) | (1u << 7) | (1u << 6);
  /* GPIO0's pad: no pull-up, no pull-down, digital input off. */
  IO_MUX(ADC_PIN) = 0;
}

int adc_read(uint32_t channel, uint32_t atten) {
  SARADC_INT_CLR = ADC1_DONE;                    /* forget an old DONE */
  SARADC_ONETIME = adc_onetime(channel, atten);  /* ADC1, the channel, START 0 */
  /* START must stay 0 for at least 3 cycles of the controller's clock
   * before it goes to 1; for this clock ESP-IDF's wait works out to 3 us. */
  delay_us(3);
  SARADC_ONETIME |= START;                       /* START: 0 -> 1 */
  uint32_t t0 = now_us();
  while (!(SARADC_INT_RAW & ADC1_DONE)) {        /* poll until DONE */
    if (now_us() - t0 > 10000u) {
      SARADC_ONETIME = 0;
      return -1;
    }
  }
  int code = (int)(SARADC_1_DATA & ADC_MAX_CODE); /* the low 12 bits */
  SARADC_ONETIME = 0;
  return code;
}
