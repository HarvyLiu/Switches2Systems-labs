/*
 * tests/headers.c: c3.h and the lab's headers together in one file, with
 * every register the lab uses once. make test compiles it for the chip
 * with -Werror, so a typing mistake in a header, or a name two headers
 * both define, fails the build. It is never run.
 */
#include "../c3.h"
#include "../wdt.h"
#include "../uart0.h"
#include "../systimer.h"
#include "../pwm_math.h"
#include "../pwm.h"

uint32_t every_register(void) {
  uint32_t sum = UART0_STATUS + UART0_FIFO + (UART_FIFO_CNT_V << UART_TXFIFO_CNT_S);
  SYSTEM_PERIP_CLK_EN0 |= SYS_SYSTIMER | SYS_LEDC;
  SYSTEM_PERIP_RST_EN0 &= ~SYS_LEDC;
  sum += GPIO_OUT + GPIO_IN + GPIO_FUNC_OUT_SEL(PWM_PIN) + SIG_LEDC_LS0 + OUT_SIMPLE;
  GPIO_ENABLE_W1TS = 1u << PWM_PIN;
  IO_MUX(PWM_PIN) = IOMUX_GPIO_FUNC | IOMUX_DRV2 | IOMUX_FUN_IE;
  SYSTIMER_UNIT0_OP = SYSTIMER_UNIT0_UPDATE;
  sum += (SYSTIMER_UNIT0_OP & SYSTIMER_UNIT0_VALUE_VALID) + SYSTIMER_UNIT0_HI + SYSTIMER_UNIT0_LO;
  LEDC_CONF = LEDC_CLK_EN | 3u;
  LEDC_TIMER0_CONF = LEDC_TIMER_PARA_UP | LEDC_TIMER_RST;
  LEDC_CH0_HPOINT = 0;
  LEDC_CH0_DUTY = 0;
  LEDC_CH0_CONF0 = LEDC_CH_SIG_OUT_EN | LEDC_CH_PARA_UP;
  LEDC_CH0_CONF1 = LEDC_CH_DUTY_START;
  sum += LEDC_CH0_DUTY_R + LEDC_XTAL_HZ;
  sum += TIMG0_WDTCONFIG0 + TIMG0_WDTFEED + TIMG0_WDTWPROTECT + TIMG1_WDTCONFIG0 + TIMG1_WDTWPROTECT;
  sum += RTC_WDTCONFIG0 + RTC_WDTWPROTECT + RTC_SWD_CONF + RTC_SWD_WPROTECT;
  sum += TIMG_WDT_CONF_UPDATE_EN + RTC_SWD_AUTO_FEED_EN + WDT_WKEY + SWD_WKEY;
  return sum;
}
