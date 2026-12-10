/* bb.h: I2C by hand ("bit-banging"), pure logic (bb.c).
 *
 * bb.c never touches a register: it moves the two lines through the four
 * functions in a struct bb_lines. On the chip they are bbpins.c's, which
 * work GPIO4 (SDA) and GPIO5 (SCL); in make test they are a simulated bus
 * with a simulated target on it (tests/test_i2c.c).
 *
 * Both lines are open drain: the controller only ever pulls a line low or
 * lets it go, and the pull-up makes a line nobody pulls read 1. So
 * sda(1) means "let go of SDA", not "drive it high".
 */
#ifndef BB_H
#define BB_H

#include <stdint.h>

struct bb_lines {
  void (*sda)(int level);   /* 0: pull SDA low; 1: let it go */
  void (*scl)(int level);   /* the same for SCL */
  int (*sda_in)(void);      /* the level on SDA now: 0 or 1 */
  void (*half)(void);       /* wait half a clock period (5 us for 100 kHz) */
};

/* START (or a repeated START): SDA falls while SCL is high. Leaves SCL low. */
void bb_start(const struct bb_lines *b);

/* STOP: SDA rises while SCL is high. Leaves both lines let go. */
void bb_stop(const struct bb_lines *b);

/* Checkpoint 2. Send one byte, most significant bit first, then clock the
 * ninth bit with SDA let go, so the target can answer. Returns 1 if the
 * target pulled SDA low (ACK), 0 if SDA stayed high (NACK).
 * Called with SCL low (after bb_start or another byte); leaves SCL low. */
int bb_write_byte(const struct bb_lines *b, uint8_t byte);

/* Receive one byte, most significant bit first, then send the ninth bit:
 * ack 1 pulls SDA low (ACK: "send more"), ack 0 lets it go (NACK: "that
 * was the last"). Called with SCL low; leaves SCL low. */
uint8_t bb_read_byte(const struct bb_lines *b, int ack);

/* Read n registers (n >= 1) from target addr7, starting at register reg:
 * START, address + write, reg, repeated START, address + read, n bytes,
 * STOP. Returns 1 if the target ACKed all three bytes we sent, else 0
 * (then it sends STOP at once, and out[] is not filled). */
int bb_read_reg(const struct bb_lines *b, uint8_t addr7, uint8_t reg, uint8_t *out, int n);

#endif
