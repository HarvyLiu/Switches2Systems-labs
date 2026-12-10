/* spi2.h: GP-SPI2 as the SPI controller, the way the course's Wokwi probe
 * drove it (spi2.c). The course's pins: SCK GPIO6, MOSI GPIO7, MISO GPIO2,
 * and chip select on GPIO10, driven by hand as a plain GPIO output. */
#ifndef SPI2_H
#define SPI2_H

#include <stdint.h>

#define SPI2_OK       0
#define SPI2_BAD_LEN  (-1)   /* n is not 1 to 64 */
#define SPI2_TIMEOUT  (-2)   /* the controller did not finish within 20 ms */

/* GP-SPI2 at 400 kHz in mode 0 (SCK idles low, data sampled on the rising
 * edge), most significant bit first, full duplex; CS high (not selected). */
void spi2_init(void);

/* One transaction: clocks n bytes (1 to 64) out of tx on MOSI and, at the
 * same time, n bytes in from MISO into rx. CS is not touched. */
int spi2_xfer(const uint8_t *tx, uint8_t *rx, int n);

void cs_select(void);     /* CS low: the device listens */
void cs_deselect(void);   /* CS high */

#endif
