/*
 * endian.c: one 32-bit word seen two ways at once, with a union.
 *
 *   make endian && ./endian
 *
 * The members of a union share the same bytes. Store the word through
 * `value`, read it back through `bytes`, and you see the order this
 * computer keeps the four bytes in memory.
 */
#include <stdint.h>
#include <stdio.h>

union word {
    uint32_t value;   /* the word as one number */
    uint8_t bytes[4]; /* the same four bytes, lowest address first */
};

int main(void)
{
    union word w;
    w.value = 0x00a00293; /* addi x5, x0, 10 */

    printf("value: 0x%08x\n", w.value);
    printf("bytes:");
    for (int i = 0; i < 4; i++)
        printf(" %02x", w.bytes[i]);
    printf("\n");
    printf("so this computer is %s-endian\n", w.bytes[0] == 0x93 ? "little" : "big");
    return 0;
}
