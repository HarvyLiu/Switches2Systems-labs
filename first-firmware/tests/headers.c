/*
 * tests/headers.c: the lab's headers together in one file, with the
 * registers the lab uses. make test compiles it for the chip with -Werror,
 * so a typing mistake in a header, or a name two headers both define, fails
 * the build. It is never run.
 */
#include "../c3.h"
#include "../wdt.h"
#include "../uart0.h"
#include "../systimer.h"
#include "../pins.h"
#include "../route.h"

uint32_t every_register(void) {
  uint32_t sum = UART0_STATUS + UART0_FIFO + (UART_FIFO_CNT_V << UART_TXFIFO_CNT_S);
  SYSTEM_PERIP_CLK_EN0 |= SYS_SYSTIMER;
  sum += GPIO_OUT + GPIO_IN + GPIO_FUNC_OUT_SEL(LED_PIN) + GPIO_FUNC_OUT_SEL(TX7_PIN);
  GPIO_OUT_W1TS = 1u; GPIO_OUT_W1TC = 1u; GPIO_ENABLE_W1TS = 1u; GPIO_ENABLE_W1TC = 1u;
  IO_MUX(LED_PIN) = IOMUX_GPIO_FUNC | IOMUX_DRV2 | IOMUX_FUN_IE | IOMUX_FUN_PU | IOMUX_FUN_PD;
  sum += OUT_SIMPLE + SIG_U0TXD + iomux_value(1, 2, 1, 0, 0) + out_sel_value(SIG_U0TXD, 1);
  SYSTIMER_UNIT0_OP = SYSTIMER_UNIT0_UPDATE;
  sum += (SYSTIMER_UNIT0_OP & SYSTIMER_UNIT0_VALUE_VALID) + SYSTIMER_UNIT0_HI + SYSTIMER_UNIT0_LO;
  watchdogs_off();
  systimer_init();
  pin_output(LED_PIN, OUT_SIMPLE);
  route_pins();
  put_char('x'); put_str("y"); put_dec(sum); put_hex(sum);
  sum += (uint32_t)get_char() + now_us();
  delay_us(1);
  return sum;
}
