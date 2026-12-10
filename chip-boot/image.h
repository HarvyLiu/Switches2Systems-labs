/* image.h: read an ESP32-C3 firmware image, the file `esptool elf2image`
 * makes and the chip's ROM bootloader loads (image.c).
 *
 * The format (esptool documentation, "Firmware Image Format"; every number
 * of more than one byte is little-endian):
 *
 *   offset 0   the 8-byte header: byte 0 the magic number 0xE9, byte 1 the
 *              number of segments, bytes 2-3 flash settings, bytes 4-7 the
 *              entry point (where the ROM jumps when it has loaded them)
 *   offset 8   the 16-byte extended header; its last byte (offset 23) is 1
 *              when a SHA-256 hash comes after the checksum
 *   offset 24  the segments, one after another; each is an 8-byte header
 *              (4 bytes: the address to load it to, 4 bytes: its length)
 *              and then that many bytes of data
 *   then       zeros, until the file is one byte short of a multiple of 16,
 *              and the checksum byte: 0xEF XOR every byte of segment data
 *   then       the 32-byte SHA-256, if offset 23 says so
 */
#ifndef IMAGE_H
#define IMAGE_H
#include <stddef.h>
#include <stdint.h>

#define IMAGE_MAGIC        0xE9u
#define IMAGE_HEADER_BYTES 24u    /* the header and the extended header */
#define IMAGE_MAX_SEGMENTS 16u    /* the course's limit for this parser */

/* What image_parse returns. */
enum {
  IMAGE_OK = 0,
  IMAGE_TOO_SHORT = -1,       /* fewer than 24 bytes: no room for the headers */
  IMAGE_BAD_MAGIC = -2,       /* byte 0 is not 0xE9 */
  IMAGE_TOO_MANY = -3,        /* more than IMAGE_MAX_SEGMENTS segments */
  IMAGE_CUT_SHORT = -4,       /* a segment, or the checksum byte, runs past the end of the file */
};

struct segment {
  uint32_t load_addr;   /* where the ROM copies the data to */
  uint32_t len;         /* how many bytes of data */
  uint32_t header_off;  /* where its 8-byte header starts in the file */
  uint32_t data_off;    /* where its data starts in the file */
};

struct image {
  uint32_t nseg;        /* how many segments */
  uint32_t entry;       /* the entry point */
  uint32_t hash_appended;   /* 1 if a SHA-256 follows the checksum */
  struct segment seg[IMAGE_MAX_SEGMENTS];
  uint32_t checksum_off;    /* where the checksum byte is in the file */
  uint8_t checksum;     /* the checksum byte stored in the file */
  uint8_t computed;     /* 0xEF XOR every byte of segment data */
};

/* Step 1: the 32-bit number in p[0..3], little-endian (p[0] is the low byte). */
uint32_t le32(const uint8_t *p);

/* Step 1: the header. Checks the length (at least 24 bytes) and the magic
 * number, then fills in im->nseg, im->entry and im->hash_appended. */
int image_header(const uint8_t *b, size_t n, struct image *im);

/* Step 2: the segments. Reads im->nseg segment headers, starting at offset
 * 24, into im->seg[]; each segment's data must fit in the file. */
int image_segments(const uint8_t *b, size_t n, struct image *im);

/* Step 3: the checksum. Finds the checksum byte after the last segment and
 * the zeros, reads it into im->checksum, and computes im->computed. */
int image_checksum(const uint8_t *b, size_t n, struct image *im);

/* All three, in order (given). Returns IMAGE_OK or the first error. */
int image_parse(const uint8_t *b, size_t n, struct image *im);

#endif
