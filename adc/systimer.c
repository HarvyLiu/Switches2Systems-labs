/* systimer.c: microseconds from the SYSTIMER (TRM v1.4 chapter 10).
 *
 * The SYSTIMER's unit 0 is a 52-bit counter that counts at 16 MHz from
 * reset: 16 counts are one microsecond. Time things with it, not with
 * delay loops: how long an instruction takes differs between the real chip
 * and the Wokwi simulator, but 16 counts are a microsecond on both.
 *
 * To read the counter, ask for a snapshot (UPDATE), wait until it is ready
 * (VALUE_VALID), then read its two halves: UNIT0_HI has bits 51:32 and
 * UNIT0_LO bits 31:0.
 */
#include "c3.h"
#include "systimer.h"

void systimer_init(void) {
  SYSTEM_PERIP_CLK_EN0 |= SYS_SYSTIMER;
}

uint32_t now_us(void) {
  SYSTIMER_UNIT0_OP = SYSTIMER_UNIT0_UPDATE;
  /* VALUE_VALID says the snapshot is ready. The limit only stops a
   * simulator that never sets it from hanging the program. */
  for (int i = 0; i < 1000 && !(SYSTIMER_UNIT0_OP & SYSTIMER_UNIT0_VALUE_VALID); i++) { }
  uint32_t hi = SYSTIMER_UNIT0_HI;
  uint32_t lo = SYSTIMER_UNIT0_LO;
  /* counts / 16 = bits 35:4 of the counter: the low 4 bits of hi on top of lo >> 4 */
  return (hi << 28) | (lo >> 4);
}

void delay_us(uint32_t us) {
  uint32_t start = now_us();
  while (now_us() - start < us) { }   /* unsigned subtraction: right across a wrap */
}
