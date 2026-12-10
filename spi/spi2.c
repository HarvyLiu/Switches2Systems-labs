/* spi2.c: GP-SPI2 (ESP32-C3 TRM v1.4 chapter 27) as the SPI controller,
 * CPU-controlled, full duplex, the way the course's Wokwi probe drove it.
 *
 * One transaction: put up to 64 bytes in the buffers W0-W15 (spibits.c
 * packs them), write the number of bits minus 1 to MS_DLEN, set UPDATE and
 * wait for it to clear (the settings reach the SPI clock's side), then set
 * USR and wait for it to clear (the bytes went out on MOSI, and the bytes
 * that came in on MISO are now in W0-W15). The register names say master
 * and slave; this course says controller and device.
 */
#include "c3.h"
#include "systimer.h"
#include "spibits.h"
#include "spi2.h"

#define SCK_PIN  6
#define MOSI_PIN 7
#define MISO_PIN 2
#define CS_PIN   10

#define CMD_USR    (1u << 24)
#define CMD_UPDATE (1u << 23)

void spi2_init(void) {
  SYSTEM_PERIP_CLK_EN0 |= SYS_SPI2;                /* clock on */
  SYSTEM_PERIP_RST_EN0 |= SYS_SPI2;                /* reset, then out of reset */
  SYSTEM_PERIP_RST_EN0 &= ~SYS_SPI2;
  SPI_CLK_GATE = (1u << 1) | (1u << 0);            /* MST_CLK_ACTIVE, CLK_EN; MST_CLK_SEL 0: the 40 MHz XTAL */
  SPI_SLAVE = 0;                                   /* SLAVE_MODE 0: GP-SPI2 is the controller */
  /* SCK = 40 MHz / (CLKDIV_PRE + 1) / (CLKCNT_N + 1) = 40 MHz / 2 / 50
   * = 400 kHz, with CLKCNT_H = (N + 1) / 2 - 1 = 24 and CLKCNT_L = N = 49
   * (CLK_EQU_SYSCLK 0: divide). */
  SPI_CLOCK = (1u << 18) | (49u << 12) | (24u << 6) | 49u;
  /* USR_MISO and USR_MOSI (a data phase each way), CS_SETUP, CS_HOLD,
   * DOUTDIN (both at once: full duplex). CK_OUT_EDGE 0 with CK_IDLE_EDGE 0
   * below is mode 0. */
  SPI_USER = (1u << 28) | (1u << 27) | (1u << 7) | (1u << 6) | (1u << 0);
  SPI_USER1 = 0;
  SPI_USER2 = 0;
  SPI_CTRL = 0;                                    /* WR_BIT_ORDER and RD_BIT_ORDER 0: most significant bit first */
  SPI_MISC = 1u;                                   /* CS0_DIS: the controller's own CS0 is not used; CK_IDLE_EDGE 0: SCK idles low */
  /* The pins last, each output routed (and CS set high) before it is
   * switched on. */
  GPIO_OUT_W1TS = 1u << CS_PIN;                    /* CS high: not selected */
  GPIO_FUNC_OUT_SEL(CS_PIN) = OUT_SIMPLE;          /* CS is a plain GPIO output, driven by hand */
  GPIO_FUNC_OUT_SEL(SCK_PIN) = SIG_FSPICLK;        /* the GPIO matrix: the controller's clock out ... */
  GPIO_FUNC_OUT_SEL(MOSI_PIN) = SIG_FSPID;         /* ... its data out ... */
  GPIO_FUNC_IN_SEL(SIG_FSPIQ) = SIG_IN_SEL | MISO_PIN;   /* ... and its data in */
  IO_MUX(CS_PIN) = IOMUX_GPIO_FUNC | IOMUX_DRV2 | IOMUX_FUN_IE;
  IO_MUX(SCK_PIN) = IOMUX_GPIO_FUNC | IOMUX_DRV2 | IOMUX_FUN_IE;
  IO_MUX(MOSI_PIN) = IOMUX_GPIO_FUNC | IOMUX_DRV2 | IOMUX_FUN_IE;
  IO_MUX(MISO_PIN) = IOMUX_GPIO_FUNC | IOMUX_FUN_IE | IOMUX_FUN_PU;
  GPIO_ENABLE_W1TC = 1u << MISO_PIN;               /* MISO is an input */
  GPIO_ENABLE_W1TS = (1u << CS_PIN) | (1u << SCK_PIN) | (1u << MOSI_PIN);
}

int spi2_xfer(const uint8_t *tx, uint8_t *rx, int n) {
  uint32_t w[16];
  int words = spi_pack(tx, n, w);
  if (words == 0) return SPI2_BAD_LEN;
  for (int k = 0; k < words; k++) SPI_W(k) = w[k];
  SPI_MS_DLEN = (uint32_t)(8 * n - 1);             /* the number of bits, minus 1 */
  SPI_CMD = CMD_UPDATE;
  uint32_t t0 = now_us();
  while (SPI_CMD & CMD_UPDATE) {
    if (now_us() - t0 > 20000u) return SPI2_TIMEOUT;
  }
  SPI_CMD = CMD_USR;                               /* start */
  t0 = now_us();
  while (SPI_CMD & CMD_USR) {                      /* USR clears itself when the transaction is done */
    if (now_us() - t0 > 20000u) return SPI2_TIMEOUT;
  }
  for (int k = 0; k < words; k++) w[k] = SPI_W(k);
  spi_unpack(w, n, rx);
  return SPI2_OK;
}

void cs_select(void) { GPIO_OUT_W1TC = 1u << CS_PIN; }
void cs_deselect(void) { GPIO_OUT_W1TS = 1u << CS_PIN; }
