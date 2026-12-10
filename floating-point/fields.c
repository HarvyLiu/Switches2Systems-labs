/* fields.c: print the three fields of some floats, using your fpbits.c. */
#include <stdio.h>
#include "fpbits.h"

static void show(float f) {
    uint32_t bits = float_to_bits(f);
    printf("%-5g bits=0x%08x sign=%u exp=%u frac=0x%06x\n", (double)f,
           (unsigned)bits, float_sign(bits), float_exp(bits),
           (unsigned)float_frac(bits));
}

int main(void) {
    show(6.5f);
    show(-2.5f);
    show(0.1f);
    show(1.0f);
    return 0;
}
