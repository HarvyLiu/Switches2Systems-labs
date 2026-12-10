/*
 * image.c (yours, 36.2, checkpoint 3): the two image buffers and the two
 * files they become. README.md, "Checkpoint 3", has the rules.
 */
#include "s2as.h"

/* Given: the buffers. text_bytes[k] is the byte at TEXT_BASE + k, and
   data_bytes[k] the byte at DATA_BASE + k. */
uint8_t text_bytes[TEXT_MAX];
uint32_t text_size;
uint8_t data_bytes[DATA_MAX];
uint32_t data_size;

/*
 * TODO bytes: store the low n bytes (1, 2 or 4) of value at address addr of
 * section sec (SEC_TEXT or SEC_DATA), little-endian: the low byte at the
 * lowest address. Take each byte with a shift, so the order is the same
 * on every machine. Then grow text_size or data_size to cover them.
 * pass2.c has already checked that they fit.
 */
void put_bytes(int sec, uint32_t addr, uint32_t value, int n)
{
    (void)sec; (void)addr; (void)value; (void)n;
    todo("put_bytes() in image.c (36.2)");
}

/*
 * TODO bytes: write out.text.bin (text_size bytes of text_bytes) and
 * out.data.bin (data_size bytes of data_bytes; 0 bytes is fine). Open each
 * with fopen(name, "wb"), and check fopen, fwrite and fclose: on a failure
 * call perror(name) and return -1. If the text file was written and the
 * data file fails, remove() the text file first, so that no half pair is
 * left behind. Return 0.
 */
int write_image(const char *out)
{
    (void)out;
    todo("write_image() in image.c (36.2)");
    return -1;
}
