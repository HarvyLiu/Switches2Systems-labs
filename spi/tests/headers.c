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
#include "../spibits.h"
#include "../spi2.h"
#include "../sd.h"

uint32_t every_register(void) {
  uint32_t sum = UART0_STATUS + UART0_FIFO + (UART_FIFO_CNT_V << UART_TXFIFO_CNT_S);
  SYSTEM_PERIP_CLK_EN0 |= SYS_SYSTIMER | SYS_SPI2;
  SYSTEM_PERIP_RST_EN0 &= ~SYS_SPI2;
  sum += GPIO_OUT + GPIO_IN + GPIO_FUNC_IN_SEL(SIG_FSPIQ) + GPIO_FUNC_OUT_SEL(6);
  GPIO_OUT_W1TS = 1u; GPIO_OUT_W1TC = 1u; GPIO_ENABLE_W1TS = 1u; GPIO_ENABLE_W1TC = 1u;
  sum += SIG_IN_SEL + OUT_SIMPLE + SIG_FSPICLK + SIG_FSPIQ + SIG_FSPID + SIG_FSPICS0;
  IO_MUX(6) = IOMUX_GPIO_FUNC | IOMUX_DRV2 | IOMUX_FUN_IE | IOMUX_FUN_PU;
  sum += SYSTIMER_CONF + SYSTIMER_UNIT0_HI + SYSTIMER_UNIT0_LO;
  sum += SPI_CMD + SPI_CTRL + SPI_CLOCK + SPI_USER + SPI_USER1 + SPI_USER2 + SPI_MS_DLEN + SPI_MISC;
  sum += SPI_W(0) + SPI_W(15) + SPI_SLAVE + SPI_CLK_GATE;
  sum += TIMG0_WDTCONFIG0 + RTC_WDTCONFIG0 + RTC_SWD_CONF;
  watchdogs_off();
  systimer_init();
  put_char('x'); put_str("y"); put_dec(sum); put_hex(sum);
  sum += (uint32_t)get_char() + now_us();
  delay_us(1);
  uint8_t b[6] = { 0 }, r[6];
  uint32_t w[16] = { 0 };
  sum += (uint32_t)spi_pack(b, 6, w);
  spi_unpack(w, 6, r);
  spi2_init();
  cs_select();
  sum += (uint32_t)spi2_xfer(b, r, 6) + SPI2_OK + (uint32_t)SPI2_BAD_LEN + (uint32_t)SPI2_TIMEOUT;
  cs_deselect();
  sd_cmd(b, 0, 0);
  return sum + crc7(b, 5) + (uint32_t)sd_find_r1(r, 6, 0) + SPI_MAX_BYTES;
}
