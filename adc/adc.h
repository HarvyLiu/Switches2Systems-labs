/* adc.h: one-shot readings from the ESP32-C3's ADC1 (adc.c). */
#ifndef ADC_H
#define ADC_H

#include <stdint.h>

#define ADC_PIN       0   /* GPIO0 is ADC1 channel 0 (TRM v1.4 chapter 34) */
#define ADC_CHANNEL   0
#define ADC_ATTEN_12DB 3  /* ONETIME_ATTEN 3: 12 dB, the widest range */

void adc_init(void);                             /* clock, power and GPIO0; call once */
int adc_read(uint32_t channel, uint32_t atten);  /* one 12-bit code, 0..4095, or -1 if no DONE in 10 ms */

#endif
