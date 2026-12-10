/* i2cbits.c: the bytes and words of an I2C read (i2cbits.h says what each
 * function returns). Pure logic: it uses no register, only c3.h's I2C_OP_
 * numbers, so make test checks it on your own computer. */
#include "c3.h"
#include "i2cbits.h"

uint8_t i2c_addr_byte(uint8_t addr7, int read) {
  /* TODO (checkpoint 1): the address in bits 7:1, read (0 or 1) in bit 0. */
  (void)addr7;
  (void)read;
  return 0;
}

uint32_t i2c_cmd(uint32_t op, uint32_t ack_val, uint32_t ack_exp, uint32_t ack_en, uint32_t byte_num) {
  /* TODO (checkpoint 3): shift each field to its place and OR them together. */
  (void)op;
  (void)ack_val;
  (void)ack_exp;
  (void)ack_en;
  (void)byte_num;
  return 0;
}

int i2c_build_read(uint8_t addr7, uint8_t reg, int n, uint32_t cmd[8], uint8_t tx[3]) {
  /* TODO (checkpoint 4): the three bytes to send, then the commands with
   * i2c_cmd() and the I2C_OP_ numbers (c3.h; RSTART is also the first
   * START). Each WRITE checks the ACK (ack_en 1, ack_exp 0). */
  (void)addr7;
  (void)reg;
  (void)n;
  (void)cmd;
  (void)tx;
  return 0;
}

int32_t be16(uint8_t hi, uint8_t lo) {
  /* TODO (checkpoint 5): put the 16 bits together, then make bit 15 count
   * as -32768 (two's complement). */
  (void)hi;
  (void)lo;
  return 0;
}

int32_t accel_mg(int32_t raw, int fs_sel) {
  /* TODO (checkpoint 6): raw counts * 1000 / (counts per g). */
  (void)raw;
  (void)fs_sel;
  return 0;
}
