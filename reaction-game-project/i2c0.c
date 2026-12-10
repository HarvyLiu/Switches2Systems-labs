/* i2c0.c: the I2C controller I2C0 (ESP32-C3 TRM v1.4 chapter 28), the
 * i2c lab's i2c0.c with only the write: we put the bytes in its TX RAM (by
 * writing I2C_DATA), write a command list into I2C_COMD(0..2), and start
 * it. It raises a bit in I2C_INT_RAW when it is done (TRANS_COMPLETE) or
 * when a byte got no ACK (NACK).
 */
#include "c3.h"
#include "systimer.h"
#include "i2c0.h"

#define SDA_PIN 4
#define SCL_PIN 5

#define INT_ARB_LOST       (1u << 5)
#define INT_TRANS_COMPLETE (1u << 7)
#define INT_TIME_OUT       (1u << 8)
#define INT_NACK           (1u << 10)

void i2c0_init(void) {
  SYSTEM_PERIP_CLK_EN0 |= SYS_I2C_EXT0;              /* clock on */
  SYSTEM_PERIP_RST_EN0 |= SYS_I2C_EXT0;              /* reset, then out of reset */
  SYSTEM_PERIP_RST_EN0 &= ~SYS_I2C_EXT0;
  I2C_CLK_CONF = 1u << 21;                           /* SCLK_ACTIVE, the 40 MHz XTAL clock, divider 1 */
  /* CLK_EN, MS_MODE (controller), RX_FULL_ACK_LEVEL, SCL_FORCE_OUT and SDA_FORCE_OUT */
  I2C_CTR = (1u << 8) | (1u << 4) | (1u << 3) | (1u << 1) | (1u << 0);
  I2C_FIFO_CONF &= ~(1u << 10);                      /* NONFIFO_EN 0: TX and RX RAM as FIFOs */
  /* 100 kHz: the values ESP-IDF's i2c_ll.h computes for a 40 MHz clock
   * (half a period is 200 clocks). */
  I2C_SCL_LOW_PERIOD = 199;
  I2C_SCL_HIGH_PERIOD = 102u | (98u << 9);
  I2C_SDA_HOLD = 49;
  I2C_SDA_SAMPLE = 99;
  I2C_SCL_START_HOLD = 199;
  I2C_SCL_RSTART_SETUP = 199;
  I2C_SCL_STOP_HOLD = 199;
  I2C_SCL_STOP_SETUP = 199;
  I2C_TO = (1u << 5) | 12u;                          /* the bus time-out on */
  I2C_CTR |= 1u << 11;                               /* CONF_UPGATE: use the new settings */
  /* The pins last, once the controller is set up and idle (both lines let
   * go), and each output routed before it is switched on: no false START. */
  GPIO_FUNC_OUT_SEL(SDA_PIN) = SIG_I2C0_SDA;         /* the GPIO matrix: out ... */
  GPIO_FUNC_OUT_SEL(SCL_PIN) = SIG_I2C0_SCL;
  GPIO_FUNC_IN_SEL(SIG_I2C0_SDA) = SIG_IN_SEL | SDA_PIN;   /* ... and back in */
  GPIO_FUNC_IN_SEL(SIG_I2C0_SCL) = SIG_IN_SEL | SCL_PIN;
  for (int pin = SDA_PIN; pin <= SCL_PIN; pin++) {
    IO_MUX(pin) = IOMUX_GPIO_FUNC | IOMUX_DRV2 | IOMUX_FUN_IE | IOMUX_FUN_PU;
    GPIO_PIN(pin) |= 1u << 2;                        /* PAD_DRIVER 1: open drain */
    GPIO_ENABLE_W1TS = 1u << pin;
  }
}

static void fifo_reset(void) {
  I2C_FIFO_CONF |= (1u << 13) | (1u << 12);          /* TX_FIFO_RST, RX_FIFO_RST */
  I2C_FIFO_CONF &= ~((1u << 13) | (1u << 12));
}

/* Start the command list and wait until it ends (at most 20 ms). */
static int run(void) {
  I2C_INT_CLR = 0x3FFFFu;
  I2C_CTR |= 1u << 11;                               /* CONF_UPGATE */
  I2C_CTR |= 1u << 5;                                /* TRANS_START */
  uint32_t t0 = now_us();
  for (;;) {
    uint32_t r = I2C_INT_RAW;
    if (r & (INT_TRANS_COMPLETE | INT_NACK | INT_TIME_OUT | INT_ARB_LOST)) {
      delay_us(200);                                 /* let the STOP finish */
      r = I2C_INT_RAW;
      if (r & INT_NACK) {                            /* the controller stopped: reset its state machine */
        I2C_CTR |= 1u << 10;
        I2C_CTR &= ~(1u << 10);
        return I2C0_NACK;
      }
      return (r & INT_TRANS_COMPLETE) ? I2C0_OK : I2C0_TIMEOUT;
    }
    if (now_us() - t0 > 20000u) return I2C0_TIMEOUT;
  }
}

int i2c0_write(uint8_t addr7, uint8_t first, const uint8_t *buf, uint32_t n) {
  if (n > 30) return I2C0_TIMEOUT;
  fifo_reset();
  I2C_DATA = (uint32_t)addr7 << 1;                   /* the address byte: R/W bit 0 = write */
  I2C_DATA = first;
  for (uint32_t i = 0; i < n; i++) I2C_DATA = buf[i];
  I2C_COMD(0) = I2C_CMD(I2C_OP_RSTART, 0u, 0u, 0u, 0u);
  I2C_COMD(1) = I2C_CMD(I2C_OP_WRITE, 0u, 0u, 1u, 2u + n);   /* ack_en: check each byte's ACK */
  I2C_COMD(2) = I2C_CMD(I2C_OP_STOP, 0u, 0u, 0u, 0u);
  return run();
}
