/*
 * tests/headers.c: c3.h and the lab's headers together in one file, with
 * the registers this lab uses. make test compiles it for the chip with
 * -Werror, so a typing mistake in a header, or a name two headers both
 * define, fails the build. It is never run.
 */
#include "../c3.h"
#include "../wdt.h"
#include "../uart0.h"
#include "../systimer.h"
#include "../adcmath.h"
#include "../adc.h"

uint32_t every_register(void) {
  uint32_t sum = UART0_STATUS + UART0_FIFO + (UART_FIFO_CNT_V << UART_TXFIFO_CNT_S);
  SYSTEM_PERIP_CLK_EN0 |= SYS_SYSTIMER | SYS_APB_SARADC;
  SYSTEM_PERIP_RST_EN0 &= ~SYS_APB_SARADC;
  IO_MUX(ADC_PIN) = 0;
  SYSTIMER_UNIT0_OP = SYSTIMER_UNIT0_UPDATE;
  sum += (SYSTIMER_UNIT0_OP & SYSTIMER_UNIT0_VALUE_VALID) + SYSTIMER_UNIT0_HI + SYSTIMER_UNIT0_LO;
  sum += SARADC_CTRL + SARADC_ONETIME + SARADC_1_DATA + SARADC_INT_RAW + SARADC_INT_CLR + SARADC_CLKM_CONF;
  watchdogs_off();
  systimer_init();
  adc_init();
  put_char('x'); put_str("y"); put_dec(sum); put_hex(sum);
  sum += (uint32_t)get_char() + now_us();
  delay_us(1);
  uint16_t codes[2] = { 1, 2 };
  sum += adc_code_to_mv(1, 3300) + divider_mv(3300, 1, 1) + adc_mv_to_code(1, 3300);
  sum += adc_onetime(ADC_CHANNEL, ADC_ATTEN_12DB) + adc_average(codes, 2);
  return sum + (uint32_t)adc_read(ADC_CHANNEL, ADC_ATTEN_12DB);
}
