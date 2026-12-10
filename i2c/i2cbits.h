/* i2cbits.h: the bytes and words of an I2C read, pure logic (i2cbits.c):
 * no registers, so make test checks it on your own computer.
 *
 * The bus roles are controller and target (NXP UM10204, Rev. 7.0); the
 * ESP32-C3's register names say master and slave (MS_MODE).
 */
#ifndef I2CBITS_H
#define I2CBITS_H

#include <stdint.h>

/* Checkpoint 1. The first byte after a START: the 7-bit target address in
 * bits 7:1, and the R/W bit in bit 0 (0 = write, 1 = read).
 * i2c_addr_byte(0x68, 0) is 0xd0. */
uint8_t i2c_addr_byte(uint8_t addr7, int read);

/* Checkpoint 3. One command word for the I2C controller's command list
 * (c3.h, I2C_COMD(n)): op_code in bits 13:11, ack_val in bit 10, ack_exp in
 * bit 9, ack_en in bit 8, byte_num in bits 7:0. */
uint32_t i2c_cmd(uint32_t op, uint32_t ack_val, uint32_t ack_exp, uint32_t ack_en, uint32_t byte_num);

/* Checkpoint 4. The command list and the bytes to send for reading n
 * registers (1 to 32) from target addr7, starting at register reg:
 *   START, address + write, reg, repeated START, address + read,
 *   n bytes read (ACK after each but the last, NACK after the last), STOP.
 * Fills tx[0..2] with the three bytes the controller sends, cmd[] with the
 * command words in order, and returns how many commands it wrote (at most
 * 8, the number of command registers). For n outside 1..32 it returns 0. */
int i2c_build_read(uint8_t addr7, uint8_t reg, int n, uint32_t cmd[8], uint8_t tx[3]);

/* Checkpoint 5. A 16-bit two's complement number sent high byte first:
 * be16(0x40, 0x00) is 16384, be16(0xc0, 0x00) is -16384. */
int32_t be16(uint8_t hi, uint8_t lo);

/* Checkpoint 6. An accelerometer reading in thousandths of a g (mg).
 * fs_sel is the range (0: +-2 g, 1: +-4 g, 2: +-8 g, 3: +-16 g), which gives
 * 16384, 8192, 4096 or 2048 counts per g. The result is rounded toward
 * zero, as C's integer division does: accel_mg(17, 0) is 1. */
int32_t accel_mg(int32_t raw, int fs_sel);

#endif
