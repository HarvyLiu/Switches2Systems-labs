/*
 * tests/test_image.c: tests image.c on your own computer (not on the chip),
 * built with the sanitizers. make test runs it.
 *
 * It reads tests/tiny.bin (a small image esptool made; tests/tiny.s says
 * how) and some images it builds itself, in memory, the way esptool lays
 * them out. Each check prints PASS or FAIL; the exit status is the number
 * of FAILs. Each step's checks fill in what earlier steps would have
 * found, so a step can pass before the steps above it do.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../image.h"

static int failed;

static void check(int ok, const char *topic, const char *what) {
  printf("%s  %s: %s\n", ok ? "PASS" : "FAIL", topic, what);
  if (!ok) failed++;
}

/* A copy of the first n bytes of b in a buffer of exactly n bytes, so the
 * address sanitizer stops a read past the end. */
static uint8_t *copy(const uint8_t *b, size_t n) {
  uint8_t *c = malloc(n ? n : 1);
  if (!c) { perror("malloc"); exit(99); }
  memcpy(c, b, n);
  return c;
}

static uint8_t *read_file(const char *path, size_t *n) {
  FILE *f = fopen(path, "rb");
  if (!f) { perror(path); exit(99); }
  uint8_t buf[4096];
  *n = fread(buf, 1, sizeof buf, f);
  fclose(f);
  return copy(buf, *n);
}

static const char *const ERR[] = { "IMAGE_OK", "IMAGE_TOO_SHORT", "IMAGE_BAD_MAGIC", "IMAGE_TOO_MANY", "IMAGE_CUT_SHORT" };
static const char *err_name(int r) { return r <= 0 && r >= -4 ? ERR[-r] : "not an IMAGE_ value"; }

/* An image laid out as esptool does: the headers (chip ID 5, no hash),
 * the segments, zeros up to one byte short of a multiple of 16, then the
 * checksum. Returns its length. */
struct seg_spec { uint32_t addr; uint32_t len; uint8_t step; };
static size_t build(uint8_t *b, const struct seg_spec *s, unsigned nseg, uint8_t *sum) {
  memset(b, 0, 256);
  b[0] = 0xE9; b[1] = (uint8_t)nseg;
  b[4] = 0x00; b[5] = 0x00; b[6] = 0x38; b[7] = 0x40;   /* entry 0x40380000 */
  b[12] = 5;                                             /* chip ID 5: the ESP32-C3 */
  size_t off = 24;
  uint8_t x = 0xEF;
  for (unsigned k = 0; k < nseg; k++) {
    for (int i = 0; i < 4; i++) b[off + i] = (uint8_t)(s[k].addr >> (8 * i));
    for (int i = 0; i < 4; i++) b[off + 4 + i] = (uint8_t)(s[k].len >> (8 * i));
    off += 8;
    for (uint32_t i = 0; i < s[k].len; i++) { b[off] = (uint8_t)(i * s[k].step + 7); x ^= b[off]; off++; }
  }
  off |= 15u;
  b[off] = x;
  *sum = x;
  return off + 1;
}

/* What tests/tiny.bin holds (esptool --chip esp32c3 image_info tests/tiny.bin). */
static const struct segment TINY[2] = {
  { 0x3FC90000u, 8, 0x18, 0x20 },
  { 0x40380000u, 16, 0x28, 0x30 },
};

static void set_tiny_header(struct image *im) {
  memset(im, 0, sizeof *im);
  im->nseg = 2; im->entry = 0x40380000u; im->hash_appended = 1;
}

static void set_tiny_segments(struct image *im) {
  set_tiny_header(im);
  memcpy(im->seg, TINY, sizeof TINY);
}

static void check_le32(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3, uint32_t want) {
  const uint8_t p[4] = { b0, b1, b2, b3 };
  uint32_t got = le32(p);
  char msg[160];
  if (got == want) snprintf(msg, sizeof msg, "le32(%02x %02x %02x %02x) is 0x%08X", b0, b1, b2, b3, want);
  else snprintf(msg, sizeof msg, "le32(%02x %02x %02x %02x) is 0x%08X, not 0x%08X", b0, b1, b2, b3, got, want);
  check(got == want, "header", msg);
}

static void check_result(const char *topic, int got, int want, const char *what) {
  char msg[200];
  if (got == want) snprintf(msg, sizeof msg, "%s: %s", what, err_name(want));
  else snprintf(msg, sizeof msg, "%s: returned %d (%s), not %s", what, got, err_name(got), err_name(want));
  check(got == want, topic, msg);
}

/* One segment against what it must be. s counts from 0 in im->seg; the
 * message counts from 1, as esptool and image_info do. */
static void check_segment(const char *name, const struct image *im, unsigned s, const struct segment *want) {
  const struct segment *g = &im->seg[s];
  char msg[240];
  int ok = g->load_addr == want->load_addr && g->len == want->len &&
           g->header_off == want->header_off && g->data_off == want->data_off;
  if (ok) snprintf(msg, sizeof msg, "%s segment %u: load 0x%08X, %u bytes, header at 0x%X, data at 0x%X",
                   name, s + 1, want->load_addr, want->len, want->header_off, want->data_off);
  else snprintf(msg, sizeof msg, "%s segment %u: load 0x%08X, %u bytes, header at 0x%X, data at 0x%X; "
                "want load 0x%08X, %u bytes, header at 0x%X, data at 0x%X",
                name, s + 1, g->load_addr, g->len, g->header_off, g->data_off,
                want->load_addr, want->len, want->header_off, want->data_off);
  check(ok, "segments", msg);
}

static void check_sum(const char *name, const struct image *im, uint32_t off, uint8_t stored, uint8_t computed) {
  char msg[200];
  int ok = im->checksum_off == off && im->checksum == stored && im->computed == computed;
  if (ok) snprintf(msg, sizeof msg, "%s: checksum byte at 0x%X is 0x%02X; computed 0x%02X", name, off, stored, computed);
  else snprintf(msg, sizeof msg, "%s: checksum byte at 0x%X is 0x%02X, computed 0x%02X; want at 0x%X, 0x%02X, computed 0x%02X",
                name, im->checksum_off, im->checksum, im->computed, off, stored, computed);
  check(ok, "checksum", msg);
}

int main(void) {
  size_t n;
  uint8_t *tiny = read_file("tests/tiny.bin", &n);
  struct image im;
  char msg[200];
  int r;

  /* ---- Step 1: le32() and image_header() ---- */
  check_le32(0x78, 0x56, 0x34, 0x12, 0x12345678u);
  check_le32(0x00, 0x00, 0x38, 0x40, 0x40380000u);
  check_le32(0xEF, 0xBE, 0xAD, 0xDE, 0xDEADBEEFu);
  memset(&im, 0, sizeof im);
  r = image_header(tiny, n, &im);
  {
    int ok = r == IMAGE_OK && im.nseg == 2 && im.entry == 0x40380000u && im.hash_appended == 1;
    if (ok) snprintf(msg, sizeof msg, "tests/tiny.bin: 2 segments, entry 0x40380000, hash appended");
    else snprintf(msg, sizeof msg, "tests/tiny.bin: returned %d, %u segments, entry 0x%08X, hash_appended %u; "
                  "want 0, 2 segments, entry 0x40380000, hash_appended 1", r, im.nseg, im.entry, im.hash_appended);
    check(ok, "header", msg);
  }
  {
    uint8_t *c = copy(tiny, 23);
    memset(&im, 0, sizeof im);
    check_result("header", image_header(c, 23, &im), IMAGE_TOO_SHORT, "the first 23 bytes of tests/tiny.bin");
    free(c);
    c = copy(tiny, n);
    c[0] = 0xE8;
    check_result("header", image_header(c, n, &im), IMAGE_BAD_MAGIC, "tests/tiny.bin with byte 0 changed to 0xE8");
    free(c);
  }

  /* ---- Step 2: image_segments() ---- */
  set_tiny_header(&im);
  r = image_segments(tiny, n, &im);
  check_result("segments", r, IMAGE_OK, "tests/tiny.bin");
  check_segment("tests/tiny.bin", &im, 0, &TINY[0]);
  check_segment("tests/tiny.bin", &im, 1, &TINY[1]);
  {
    static const struct seg_spec three[3] = { { 0x3FC90000u, 8, 13 }, { 0x40380000u, 8, 1 }, { 0x40380100u, 4, 9 } };
    static const struct segment want[3] = {
      { 0x3FC90000u, 8, 0x18, 0x20 }, { 0x40380000u, 8, 0x28, 0x30 }, { 0x40380100u, 4, 0x38, 0x40 } };
    uint8_t buf[256], sum;
    size_t len = build(buf, three, 3, &sum);
    uint8_t *c = copy(buf, len);
    memset(&im, 0, sizeof im);
    im.nseg = 3;
    r = image_segments(c, len, &im);
    check_result("segments", r, IMAGE_OK, "a 3-segment image");
    for (unsigned s = 0; s < 3; s++) check_segment("the 3-segment image", &im, s, &want[s]);
    free(c);
  }
  {
    uint8_t *c = copy(tiny, 0x2C);          /* ends inside segment 2's header */
    set_tiny_header(&im);
    check_result("segments", image_segments(c, 0x2C, &im), IMAGE_CUT_SHORT, "tests/tiny.bin cut to 0x2C bytes (in segment 2's header)");
    free(c);
    c = copy(tiny, 0x38);                   /* ends inside segment 2's data */
    set_tiny_header(&im);
    check_result("segments", image_segments(c, 0x38, &im), IMAGE_CUT_SHORT, "tests/tiny.bin cut to 0x38 bytes (in segment 2's data)");
    free(c);
    set_tiny_header(&im);
    im.nseg = 17;
    check_result("segments", image_segments(tiny, n, &im), IMAGE_TOO_MANY, "17 segments");
  }
  {
    /* 16 empty segments: the most image.h allows, so not IMAGE_TOO_MANY */
    static struct seg_spec sixteen[16];
    for (unsigned k = 0; k < 16; k++) sixteen[k] = (struct seg_spec){ 0x3FC90000u + 4 * k, 0, 1 };
    uint8_t buf[256], sum;
    size_t len = build(buf, sixteen, 16, &sum);
    uint8_t *c = copy(buf, len);
    memset(&im, 0, sizeof im);
    im.nseg = 16;
    check_result("segments", image_segments(c, len, &im), IMAGE_OK, "16 empty segments, the most image.h allows");
    free(c);
  }

  /* ---- Step 3: image_checksum() ---- */
  set_tiny_segments(&im);
  r = image_checksum(tiny, n, &im);
  check_result("checksum", r, IMAGE_OK, "tests/tiny.bin");
  check_sum("tests/tiny.bin", &im, 0x4F, 0x96, 0x96);
  {
    static const struct seg_spec one[1] = { { 0x3FC90000u, 4, 3 } };
    uint8_t buf[256], sum;
    size_t len = build(buf, one, 1, &sum);
    uint8_t *c = copy(buf, len);
    memset(&im, 0, sizeof im);
    im.nseg = 1;
    im.seg[0] = (struct segment){ 0x3FC90000u, 4, 0x18, 0x20 };
    check_result("checksum", image_checksum(c, len, &im), IMAGE_OK, "a 1-segment image of 4 bytes");
    check_sum("the 1-segment image", &im, 0x2F, sum, sum);
    free(c);
  }
  {
    uint8_t *c = copy(tiny, n);
    c[0x21] ^= 0x10;                         /* one bit of segment 1's data */
    set_tiny_segments(&im);
    image_checksum(c, n, &im);
    check_sum("tests/tiny.bin with one data bit flipped", &im, 0x4F, 0x96, 0x86);
    memcpy(c, tiny, n);
    c[0x1C] ^= 0x01;                         /* a segment header byte: not part of the checksum */
    c[0x08] ^= 0xFF;                         /* an extended-header byte: not part of it either */
    set_tiny_segments(&im);
    image_checksum(c, n, &im);
    check_sum("tests/tiny.bin with two header bytes changed", &im, 0x4F, 0x96, 0x96);
    free(c);
    c = copy(tiny, 0x4F);                    /* the checksum byte is cut off */
    set_tiny_segments(&im);
    check_result("checksum", image_checksum(c, 0x4F, &im), IMAGE_CUT_SHORT, "tests/tiny.bin cut to 0x4F bytes (no checksum byte)");
    free(c);
  }

  /* ---- All three: image_parse() ---- */
  r = image_parse(tiny, n, &im);
  {
    uint32_t after = r == IMAGE_OK ? (uint32_t)(n - im.checksum_off - 1) : 0;
    int ok = r == IMAGE_OK && im.nseg == 2 && im.checksum == 0x96 && im.computed == 0x96 && after == 32;
    if (ok) snprintf(msg, sizeof msg, "image_parse(tests/tiny.bin): 2 segments, checksum 0x96 (valid), then 32 bytes of SHA-256");
    else snprintf(msg, sizeof msg, "image_parse(tests/tiny.bin) returned %d (%s), %u segments, checksum 0x%02X, computed 0x%02X, %u bytes after it",
                  r, err_name(r), im.nseg, im.checksum, im.computed, after);
    check(ok, "parse", msg);
  }

  free(tiny);
  return failed;
}
