/* bb.c: I2C by hand through the four functions of a struct bb_lines
 * (bb.h). Pure logic: no registers. make test runs it against a simulated
 * target. The rule every function keeps: SDA changes only while SCL is
 * low. A change of SDA while SCL is high is a START or a STOP.
 */
#include "bb.h"
#include "i2cbits.h"

void bb_start(const struct bb_lines *b) {
  b->sda(1);          /* both lines let go (after a byte: SDA first, SCL low) */
  b->half();
  b->scl(1);
  b->half();
  b->sda(0);          /* SDA falls while SCL is high: START */
  b->half();
  b->scl(0);          /* hold the clock low: the first bit may now be set up */
}

void bb_stop(const struct bb_lines *b) {
  b->sda(0);          /* SCL is low: SDA may change */
  b->half();
  b->scl(1);
  b->half();
  b->sda(1);          /* SDA rises while SCL is high: STOP */
  b->half();
}

int bb_write_byte(const struct bb_lines *b, uint8_t byte) {
  /* TODO (checkpoint 2): for each bit, from bit 7 down to bit 0: put it on
   * SDA (while SCL is low), wait half a period, let SCL go (high), wait,
   * pull SCL low again. Then the ninth clock: let SDA go, wait, let SCL go,
   * wait, read SDA while SCL is still high (0 is the target's ACK), and pull
   * SCL low. Return 1 for an ACK, 0 for a NACK. */
  (void)b;
  (void)byte;
  return 0;
}

uint8_t bb_read_byte(const struct bb_lines *b, int ack) {
  uint8_t v = 0;
  b->sda(1);                               /* let go: the target drives SDA */
  for (int i = 7; i >= 0; i--) {
    b->half();
    b->scl(1);
    b->half();
    v = (uint8_t)((v << 1) | (b->sda_in() & 1));   /* read while SCL is high */
    b->scl(0);
  }
  b->sda(ack ? 0 : 1);                     /* the ninth bit is ours */
  b->half();
  b->scl(1);
  b->half();
  b->scl(0);
  b->sda(1);
  return v;
}

int bb_read_reg(const struct bb_lines *b, uint8_t addr7, uint8_t reg, uint8_t *out, int n) {
  bb_start(b);
  if (!bb_write_byte(b, i2c_addr_byte(addr7, 0)) || !bb_write_byte(b, reg)) {
    bb_stop(b);
    return 0;
  }
  bb_start(b);                             /* the repeated START */
  if (!bb_write_byte(b, i2c_addr_byte(addr7, 1))) {
    bb_stop(b);
    return 0;
  }
  for (int i = 0; i < n; i++) out[i] = bb_read_byte(b, i < n - 1);
  bb_stop(b);
  return 1;
}
