/* image.c: read an ESP32-C3 firmware image (image.h has the format).
 *
 * This file runs on your own computer, not on the chip: make test builds
 * it into tests/test_image and into imginfo, which prints what it found
 * the way `esptool --chip esp32c3 image_info` does.
 */
#include <string.h>
#include "image.h"

/* TODO step 1: return the 32-bit number stored little-endian in p[0..3].
 * le32 of the bytes 78 56 34 12 is 0x12345678. */
uint32_t le32(const uint8_t *p) {
  (void)p;
  return 0;
}

/* TODO step 1: if there are fewer than IMAGE_HEADER_BYTES bytes, return
 * IMAGE_TOO_SHORT; if byte 0 is not IMAGE_MAGIC, return IMAGE_BAD_MAGIC.
 * Otherwise set im->nseg (byte 1), im->entry (bytes 4-7) and
 * im->hash_appended (byte 23), and return IMAGE_OK. */
int image_header(const uint8_t *b, size_t n, struct image *im) {
  (void)b; (void)n; (void)im;
  return IMAGE_OK;
}

/* TODO step 2: if im->nseg is more than IMAGE_MAX_SEGMENTS, return
 * IMAGE_TOO_MANY. Otherwise walk the segments from offset
 * IMAGE_HEADER_BYTES: for each, fill in im->seg[s] (header_off, load_addr,
 * len, data_off) and step over its header and its data. If a segment's
 * header or data would run past byte n - 1, return IMAGE_CUT_SHORT. */
int image_segments(const uint8_t *b, size_t n, struct image *im) {
  (void)b; (void)n; (void)im;
  return IMAGE_OK;
}

/* TODO step 3: start from 0xEF and XOR in every byte of every segment's
 * data (not the headers) into im->computed. The checksum byte comes after
 * the last segment's data and the zeros: at the first offset, from the end
 * of that data on, that is one less than a multiple of 16 (15, 31, 47, ...).
 * Set im->checksum_off and im->checksum (the byte there). If that offset
 * is not in the file, return IMAGE_CUT_SHORT. */
int image_checksum(const uint8_t *b, size_t n, struct image *im) {
  (void)b; (void)n; (void)im;
  return IMAGE_OK;
}

/* Given: the three steps in order. */
int image_parse(const uint8_t *b, size_t n, struct image *im) {
  memset(im, 0, sizeof *im);
  int r = image_header(b, n, im);
  if (r == IMAGE_OK) r = image_segments(b, n, im);
  if (r == IMAGE_OK) r = image_checksum(b, n, im);
  return r;
}
