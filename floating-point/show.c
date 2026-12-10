/* show.c: how big a float and a double are, and the bits inside them. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* memcpy copies n bytes from one place to another, without converting
 * anything. Here it copies the 4 bytes of a float into an integer, so we can
 * print the bits as they sit in memory. */
static uint32_t float_bits(float f) {
    uint32_t bits;
    memcpy(&bits, &f, sizeof bits);
    return bits;
}

static uint64_t double_bits(double d) {
    uint64_t bits;
    memcpy(&bits, &d, sizeof bits);
    return bits;
}

int main(void) {
    printf("sizeof(float)  = %zu\n", sizeof(float));
    printf("sizeof(double) = %zu\n", sizeof(double));
    printf("sizeof(0.1)    = %zu\n", sizeof(0.1));
    printf("sizeof(0.1f)   = %zu\n", sizeof(0.1f));
    printf("6.5f  = 0x%08x\n", (unsigned)float_bits(6.5f));
    printf("-2.5f = 0x%08x\n", (unsigned)float_bits(-2.5f));
    printf("0.1f  = 0x%08x\n", (unsigned)float_bits(0.1f));
    printf("0.1   = 0x%016llx\n", (unsigned long long)double_bits(0.1));
    return 0;
}
