/*
 * tests/test_i2c.c: tests i2cbits.c and bb.c on your own computer (not on
 * the chip), built with the sanitizers. make test runs it.
 *
 * bb.c is tested on a simulated bus: two open-drain lines (a line is 0 if
 * anyone pulls it low) with a simulated MPU-6050 at address 0x68 on them.
 * The simulated target only reads SDA when SCL rises and only changes SDA
 * after SCL falls, as UM10204 says a target does, and it notices a START or
 * a STOP (SDA changing while SCL is high) wherever one happens.
 *
 * Each check prints PASS or FAIL; the exit status is the number of FAILs.
 */
#include <stdio.h>
#include <string.h>
#include "../i2cbits.h"
#include "../bb.h"

static int failed;

static void check(int ok, const char *topic, const char *what) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, what);
  if (!ok) failed++;
}

/* ------------------------------------------------ the simulated bus */

enum { T_IDLE, T_RECV, T_SEND };

static struct {
  int c_sda, c_scl;          /* the controller's lines: 1 = let go, 0 = pulled low */
  int t_sda;                 /* the target's hand on SDA */
  int mode;                  /* T_IDLE: not addressed; T_RECV: reading bits; T_SEND: sending bits */
  int bits;                  /* clock rises in this byte so far (9 with the ACK bit) */
  uint8_t shift, send;       /* the byte coming in, the byte going out */
  int is_addr, have_ptr, ctl_ack;
  uint8_t ptr, regs[256];
  uint8_t seen[64];          /* every byte the target received, addresses too */
  int nseen;
  int starts, stops;
  int mid_byte;              /* START or STOP in the middle of a byte */
  int halves;                /* half() calls since SCL last changed */
  int short_phase;           /* SCL changed with no half() since its last change */
  int early_ack;             /* SDA read while SCL was low, before the ninth rise of a byte the target receives */
  long calls;                /* line changes, to stop a runaway loop */
} T;

static int line_sda(void) { return T.c_sda & T.t_sda; }

static void bus_reset(void) {
  memset(&T, 0, sizeof T);
  T.c_sda = T.c_scl = T.t_sda = 1;
  T.halves = 1;
  T.mode = T_IDLE;
  T.regs[0x75] = 0x68;                                  /* WHO_AM_I */
  T.regs[0x6B] = 0x40;                                  /* PWR_MGMT_1 at reset */
  const uint8_t accel[6] = { 0x20, 0x00, 0xc0, 0x00, 0x40, 0x00 };
  memcpy(&T.regs[0x3B], accel, 6);
}

/* The target reacts to a change on the lines (old levels before it). */
static void bus_changed(int old_sda, int old_scl) {
  int sda = line_sda(), scl = T.c_scl;
  if (old_scl == 1 && scl == 1 && old_sda != sda) {     /* a condition */
    /* One rise before it is the condition's own SCL release (a repeated
     * START, or a STOP after an ACK); two or more are bits of a byte. */
    if (T.mode != T_IDLE && T.bits > 1 && T.bits < 9) T.mid_byte++;
    T.t_sda = 1;
    T.bits = 0;
    T.shift = 0;
    if (sda == 0) {                                     /* START or repeated START */
      T.starts++;
      T.mode = T_RECV;
      T.is_addr = 1;
      T.have_ptr = 0;
    } else {                                            /* STOP */
      T.stops++;
      T.mode = T_IDLE;
    }
    return;
  }
  if (old_scl == 0 && scl == 1) {                       /* SCL rises: read */
    if (T.mode == T_RECV && T.bits < 8) T.shift = (uint8_t)((T.shift << 1) | sda);
    if (T.mode == T_SEND && T.bits == 8) T.ctl_ack = (sda == 0);
    if (T.mode != T_IDLE && T.bits < 9) T.bits++;
  } else if (old_scl == 1 && scl == 0) {                /* SCL falls: change SDA */
    if (T.mode == T_RECV && T.bits == 8) {              /* a whole byte came in */
      if (T.nseen < 64) T.seen[T.nseen++] = T.shift;
      if (T.is_addr) {
        if ((T.shift >> 1) == 0x68) T.t_sda = 0;        /* ACK */
        else T.mode = T_IDLE;                           /* not us: stay quiet */
      } else {
        if (!T.have_ptr) { T.ptr = T.shift; T.have_ptr = 1; }
        else T.regs[T.ptr++] = T.shift;
        T.t_sda = 0;                                    /* ACK */
      }
    } else if (T.mode == T_RECV && T.bits == 9) {       /* after our ACK */
      T.t_sda = 1;
      T.bits = 0;
      if (T.is_addr && (T.shift & 1)) {                 /* address + read: we send */
        T.mode = T_SEND;
        T.send = T.regs[T.ptr++];
        T.t_sda = (T.send >> 7) & 1;
      }
      T.is_addr = 0;
      T.shift = 0;
    } else if (T.mode == T_SEND) {
      if (T.bits >= 1 && T.bits < 8) T.t_sda = (T.send >> (7 - T.bits)) & 1;
      else if (T.bits == 8) T.t_sda = 1;                /* the ninth bit is the controller's */
      else if (T.bits == 9) {
        T.bits = 0;
        if (T.ctl_ack) { T.send = T.regs[T.ptr++]; T.t_sda = (T.send >> 7) & 1; }
        else { T.mode = T_IDLE; T.t_sda = 1; }
      }
    }
  }
}

static void sim_sda(int level) {
  int os = line_sda(), oc = T.c_scl;
  T.c_sda = level ? 1 : 0;
  T.calls++;
  bus_changed(os, oc);
}

static void sim_scl(int level) {
  int os = line_sda(), oc = T.c_scl;
  T.c_scl = level ? 1 : 0;
  T.calls++;
  if (T.c_scl != oc) {
    if (T.halves == 0) T.short_phase++;
    T.halves = 0;
  }
  bus_changed(os, oc);
}

static int sim_sda_in(void) {
  if (T.mode == T_RECV && T.bits == 8 && T.c_scl == 0) T.early_ack++;
  return line_sda();
}
static void sim_half(void) { T.halves++; }

static const struct bb_lines sim = { sim_sda, sim_scl, sim_sda_in, sim_half };

/* ------------------------------------------------ the checks */

static void check_addr_byte(void) {
  static const struct { uint8_t a; int r; uint8_t want; } c[] = {
    { 0x68, 0, 0xd0 }, { 0x68, 1, 0xd1 }, { 0x3c, 0, 0x78 }, { 0x50, 0, 0xa0 }, { 0x7f, 1, 0xff },
  };
  char msg[200];
  for (unsigned i = 0; i < sizeof c / sizeof c[0]; i++) {
    uint8_t got = i2c_addr_byte(c[i].a, c[i].r);
    if (got != c[i].want) {
      snprintf(msg, sizeof msg, "i2c_addr_byte(0x%02x, %d) gave 0x%02x, want 0x%02x (checkpoint 1: the address in bits 7:1, R/W in bit 0)",
               c[i].a, c[i].r, got, c[i].want);
      check(0, "i2c_addr_byte", msg);
      return;
    }
  }
  check(1, "i2c_addr_byte", "0x68 gives 0xd0 to write and 0xd1 to read");
}

static void check_bb(void) {
  char msg[240];
  const char *T2 = "bb_write_byte";

  /* 1. One byte to the target: does it arrive, and is the ACK seen? */
  bus_reset();
  bb_start(&sim);
  int ack = bb_write_byte(&sim, 0xd0);
  if (T.mid_byte || T.starts != 1 || T.stops != 0) {
    check(0, T2, "bb_write_byte(0xd0): SDA changed while SCL was high, which the target reads as a START or STOP (checkpoint 2: change SDA only while SCL is low)");
  } else if (T.nseen == 0) {
    check(0, T2, "after bb_start, bb_write_byte(0xd0) sent no whole byte: the target saw fewer than 8 clocks (checkpoint 2)");
  } else if (T.seen[0] != 0xd0) {
    snprintf(msg, sizeof msg, "bb_write_byte(0xd0): the target read 0x%02x (checkpoint 2: bit 7 first, set SDA while SCL is low)", T.seen[0]);
    check(0, T2, msg);
  } else if (T.early_ack) {
    check(0, T2, "bb_write_byte(0xd0) read SDA for the ACK while SCL was still low: read the ACK while SCL is high (checkpoint 2)");
  } else if (ack != 1) {
    snprintf(msg, sizeof msg, "bb_write_byte(0xd0) returned %d, want 1: the target pulled SDA low on the ninth clock (checkpoint 2: let SDA go, then read it while SCL is high)", ack);
    check(0, T2, msg);
  } else if (T.c_scl != 0) {
    check(0, T2, "bb_write_byte(0xd0) left SCL high: leave it low, so the next bit can be set up (checkpoint 2)");
  } else if (T.short_phase) {
    check(0, T2, "bb_write_byte(0xd0): SCL changed twice with no half() between: wait half a period before each SCL change (checkpoint 2)");
  } else {
    check(1, T2, "0xd0 reaches the target, bit 7 first, and its ACK comes back as 1");
  }

  /* 2. Nobody at 0x50: a NACK. */
  bus_reset();
  bb_start(&sim);
  ack = bb_write_byte(&sim, 0xa0);
  if (T.nseen == 0 || T.seen[0] != 0xa0) {
    check(0, T2, "bb_write_byte(0xa0) did not send 0xa0, so the NACK case is not tested yet (checkpoint 2)");
  } else if (ack != 0) {
    snprintf(msg, sizeof msg, "bb_write_byte(0xa0) returned %d with nobody at 0x50, want 0 (checkpoint 2: let SDA go before the ninth clock, so the pull-up can make it 1)", ack);
    check(0, T2, msg);
  } else {
    check(1, T2, "0xa0 (nobody at 0x50) gives 0: the NACK");
  }

  /* 3. A whole register read, bb_read_reg on top of bb_write_byte. */
  bus_reset();
  uint8_t v = 0;
  int ok = bb_read_reg(&sim, 0x68, 0x75, &v, 1);
  uint8_t six[6] = { 0 };
  int ok6 = ok ? bb_read_reg(&sim, 0x68, 0x3b, six, 6) : 0;
  static const uint8_t want6[6] = { 0x20, 0x00, 0xc0, 0x00, 0x40, 0x00 };
  if (!ok || v != 0x68) {
    snprintf(msg, sizeof msg, "bb_read_reg(0x68, 0x75) returned %d and read 0x%02x, want 1 and 0x68 (WHO_AM_I; checkpoints 1 and 2)", ok, v);
    check(0, T2, msg);
  } else if (!ok6 || memcmp(six, want6, 6) != 0) {
    snprintf(msg, sizeof msg, "bb_read_reg(0x68, 0x3b, 6 bytes) read %02x %02x %02x %02x %02x %02x, want 20 00 c0 00 40 00 (checkpoint 2)",
             six[0], six[1], six[2], six[3], six[4], six[5]);
    check(0, T2, msg);
  } else if (T.mid_byte || T.short_phase || T.starts != 4 || T.stops != 2) {
    check(0, T2, "bb_read_reg: a START or STOP came in the middle of a byte, or SCL changed with no half() between (checkpoint 2)");
  } else {
    check(1, T2, "bb_read_reg reads WHO_AM_I (0x68) and six accelerometer bytes from the simulated MPU-6050");
  }
}

static void check_cmd(void) {
  static const struct { uint32_t op, av, ae, en, n, want; } c[] = {
    { 6, 0, 0, 0, 0, 0x3000 }, { 1, 0, 0, 1, 2, 0x0902 }, { 3, 0, 0, 0, 5, 0x1805 },
    { 3, 1, 0, 0, 1, 0x1c01 }, { 2, 0, 0, 0, 0, 0x1000 }, { 1, 0, 1, 1, 3, 0x0b03 }, { 4, 0, 0, 0, 255, 0x20ff },
  };
  char msg[220];
  for (unsigned i = 0; i < sizeof c / sizeof c[0]; i++) {
    uint32_t got = i2c_cmd(c[i].op, c[i].av, c[i].ae, c[i].en, c[i].n);
    if (got != c[i].want) {
      snprintf(msg, sizeof msg, "i2c_cmd(%u, %u, %u, %u, %u) gave 0x%04x, want 0x%04x (checkpoint 3: op_code 13:11, ack_val 10, ack_exp 9, ack_en 8, byte_num 7:0)",
               (unsigned)c[i].op, (unsigned)c[i].av, (unsigned)c[i].ae, (unsigned)c[i].en, (unsigned)c[i].n, (unsigned)got, (unsigned)c[i].want);
      check(0, "i2c_cmd", msg);
      return;
    }
  }
  check(1, "i2c_cmd", "RSTART is 0x3000, a 2-byte checked WRITE 0x0902, a 1-byte READ with NACK 0x1c01, STOP 0x1000");
}

static void list_text(const uint32_t *cmd, int k, char *out, size_t size) {
  out[0] = '\0';
  for (int i = 0; i < k && i < 8; i++) {
    size_t len = strlen(out);
    snprintf(out + len, size - len, "%s%04x", i ? " " : "", (unsigned)cmd[i]);
  }
}

static int check_build_read(uint8_t reg, int n, int want_k, const uint32_t *want, const char *what) {
  uint32_t cmd[8] = { 0 };
  uint8_t tx[3] = { 0 };
  int k = i2c_build_read(0x68, reg, n, cmd, tx);
  char got_s[64], want_s[64], msg[300];
  list_text(cmd, k < 0 ? 0 : k, got_s, sizeof got_s);
  list_text(want, want_k, want_s, sizeof want_s);
  if (tx[0] != 0xd0 || tx[1] != reg || tx[2] != 0xd1) {
    snprintf(msg, sizeof msg, "i2c_build_read(0x68, 0x%02x, %d): tx is %02x %02x %02x, want d0 %02x d1 (checkpoint 4: address + write, the register, address + read)",
             reg, n, tx[0], tx[1], tx[2], reg);
    check(0, "i2c_build_read", msg);
    return 0;
  } else if (k != want_k || memcmp(cmd, want, sizeof cmd[0] * (size_t)want_k) != 0) {
    snprintf(msg, sizeof msg, "i2c_build_read(0x68, 0x%02x, %d): %d commands [%s], want %d [%s] (checkpoint 4)",
             reg, n, k, got_s, want_k, want_s);
    check(0, "i2c_build_read", msg);
    return 0;
  }
  snprintf(msg, sizeof msg, "%s: tx d0 %02x d1, commands %s", what, reg, want_s);
  check(1, "i2c_build_read", msg);
  return 1;
}

static void check_build_reads(void) {
  static const uint32_t six[7] = { 0x3000, 0x0902, 0x3000, 0x0901, 0x1805, 0x1c01, 0x1000 };
  static const uint32_t one[6] = { 0x3000, 0x0902, 0x3000, 0x0901, 0x1c01, 0x1000 };
  int a = check_build_read(0x3b, 6, 7, six, "6 bytes from 0x3b");
  int b = check_build_read(0x75, 1, 6, one, "1 byte from 0x75 (no ACKed READ)");
  if (!a || !b) return;                                 /* the edge cases only after the lists are right */
  uint32_t cmd[8];
  uint8_t tx[3];
  int k0 = i2c_build_read(0x68, 0x75, 0, cmd, tx), k33 = i2c_build_read(0x68, 0x75, 33, cmd, tx);
  char msg[200];
  snprintf(msg, sizeof msg, "n = 0 gave %d and n = 33 gave %d, want 0 and 0: the RX RAM holds 32 bytes (checkpoint 4)", k0, k33);
  check(k0 == 0 && k33 == 0, "i2c_build_read", k0 == 0 && k33 == 0 ? "n = 0 and n = 33 give no list (0)" : msg);
}

static void check_be16(void) {
  static const struct { uint8_t hi, lo; int32_t want; } c[] = {
    { 0x40, 0x00, 16384 }, { 0x00, 0x01, 1 }, { 0x20, 0x00, 8192 }, { 0x7f, 0xff, 32767 },
    { 0xc0, 0x00, -16384 }, { 0xff, 0xff, -1 }, { 0x80, 0x00, -32768 },
  };
  char msg[200];
  for (unsigned i = 0; i < sizeof c / sizeof c[0]; i++) {
    int32_t got = be16(c[i].hi, c[i].lo);
    if (got != c[i].want) {
      snprintf(msg, sizeof msg, "be16(0x%02x, 0x%02x) gave %ld, want %ld (checkpoint 5: high byte first, two's complement)",
               c[i].hi, c[i].lo, (long)got, (long)c[i].want);
      check(0, "be16", msg);
      return;
    }
  }
  check(1, "be16", "40 00 is 16384, c0 00 is -16384, ff ff is -1");
}

static void check_accel(void) {
  static const struct { int32_t raw; int fs; int32_t want; } c[] = {
    { 16384, 0, 1000 }, { -16384, 0, -1000 }, { 8192, 0, 500 }, { -1, 0, 0 }, { 17, 0, 1 },
    { -17, 0, -1 }, { 32767, 0, 1999 }, { 8192, 1, 1000 }, { -32768, 3, -16000 },
    { 300, 3, 146 }, { -300, 3, -146 },
  };
  char msg[200];
  for (unsigned i = 0; i < sizeof c / sizeof c[0]; i++) {
    int32_t got = accel_mg(c[i].raw, c[i].fs);
    if (got != c[i].want) {
      snprintf(msg, sizeof msg, "accel_mg(%ld, %d) gave %ld, want %ld (checkpoint 6: raw * 1000 / counts per g, rounded toward zero)",
               (long)c[i].raw, c[i].fs, (long)got, (long)c[i].want);
      check(0, "accel_mg", msg);
      return;
    }
  }
  check(1, "accel_mg", "16384 is 1000 mg, 8192 is 500 mg, -1 is 0 mg (toward zero)");
}

int main(void) {
  check_addr_byte();
  check_bb();
  check_cmd();
  check_build_reads();
  check_be16();
  check_accel();
  return failed;
}
