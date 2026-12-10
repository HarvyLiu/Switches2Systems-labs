/*
 * tests/headers.c: c3.h and the lab's headers together in one file, with
 * every register used once. make test compiles it for the chip with
 * -Werror, so a typing mistake in a header, or a name two headers both
 * define, fails the build. It is never run.
 */
#include "../c3.h"
#include "../wdt.h"
#include "../uart0.h"
#include "../systimer.h"
#include "../i2cbits.h"
#include "../bb.h"
#include "../bbpins.h"
#include "../i2c0.h"
#include "../mpu.h"

uint32_t every_register(void) {
  uint32_t sum = UART0_STATUS + UART0_FIFO + (UART_FIFO_CNT_V << UART_TXFIFO_CNT_S);
  SYSTEM_PERIP_CLK_EN0 |= SYS_SYSTIMER | SYS_I2C_EXT0;
  SYSTEM_PERIP_RST_EN0 &= ~SYS_I2C_EXT0;
  sum += GPIO_OUT + GPIO_IN + GPIO_PIN(4) + GPIO_FUNC_IN_SEL(SIG_I2C0_SDA) + GPIO_FUNC_OUT_SEL(4);
  GPIO_OUT_W1TS = 1u; GPIO_OUT_W1TC = 1u; GPIO_ENABLE_W1TS = 1u; GPIO_ENABLE_W1TC = 1u;
  sum += SIG_IN_SEL + OUT_SIMPLE + SIG_I2C0_SCL;
  IO_MUX(4) = IOMUX_GPIO_FUNC | IOMUX_DRV2 | IOMUX_FUN_IE | IOMUX_FUN_PU;
  SYSTIMER_UNIT0_OP = SYSTIMER_UNIT0_UPDATE;
  sum += (SYSTIMER_UNIT0_OP & SYSTIMER_UNIT0_VALUE_VALID) + SYSTIMER_UNIT0_HI + SYSTIMER_UNIT0_LO;
  sum += I2C_SCL_LOW_PERIOD + I2C_CTR + I2C_SR + I2C_TO + I2C_FIFO_CONF + I2C_DATA + I2C_INT_RAW + I2C_INT_CLR;
  sum += I2C_SDA_HOLD + I2C_SDA_SAMPLE + I2C_SCL_HIGH_PERIOD + I2C_SCL_START_HOLD + I2C_SCL_RSTART_SETUP;
  sum += I2C_SCL_STOP_HOLD + I2C_SCL_STOP_SETUP + I2C_CLK_CONF + I2C_COMD(0);
  sum += I2C_OP_WRITE + I2C_OP_STOP + I2C_OP_READ + I2C_OP_END + I2C_OP_RSTART;
  sum += TIMG0_WDTCONFIG0 + TIMG0_WDTFEED + TIMG0_WDTWPROTECT + TIMG1_WDTCONFIG0 + TIMG1_WDTWPROTECT;
  sum += RTC_WDTCONFIG0 + RTC_WDTWPROTECT + RTC_SWD_CONF + RTC_SWD_WPROTECT;
  sum += TIMG_WDT_CONF_UPDATE_EN + RTC_SWD_AUTO_FEED_EN + WDT_WKEY + SWD_WKEY;
  sum += BB_SDA_PIN + BB_SCL_PIN + I2C0_OK + I2C0_NACK + I2C0_TIMEOUT;
  sum += MPU_ADDR + MPU_ACCEL_XOUT_H + MPU_PWR_MGMT_1 + MPU_WHO_AM_I;
  return sum;
}
