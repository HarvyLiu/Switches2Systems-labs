/* test_structs: checks struct entry's layout and the three pixel functions.
 * Prints one line per test; exits 1 if any fails. */
#include <stdio.h>
#include "entry.h"
#include "pixel.h"

static int failures = 0;

static void check(const char *name, int ok, const char *why) {
    if (ok) {
        printf("PASS  %s\n", name);
    } else {
        printf("FAIL  %s: %s\n", name, why);
        failures++;
    }
}

static Pixel px(unsigned char r, unsigned char g, unsigned char b) {
    Pixel p;
    p.r = r;
    p.g = g;
    p.b = b;
    return p;
}

static int same(Pixel a, Pixel b) {
    return a.r == b.r && a.g == b.g && a.b == b.b;
}

int main(void) {
    /* The members, added up: a pointer, an int, a short and two chars. The
     * struct cannot be smaller than that, and with the biggest members first
     * it is exactly that on both the 32-bit and the 64-bit machines. */
    size_t payload = sizeof(const char *) + sizeof(int) + sizeof(short) + 2 * sizeof(char);
    char why[80];
    snprintf(why, sizeof why, "sizeof is %zu, want %zu", sizeof(struct entry), payload);
    check("struct entry has no padding", sizeof(struct entry) == payload, why);

    struct entry e;
    e.kind = 'b';
    e.name = "Harvy";
    e.year = 2026;
    e.id = 70000;
    e.active = 1;
    check("struct entry members keep their values",
          e.kind == 'b' && e.name[0] == 'H' && e.year == 2026 && e.id == 70000 && e.active == 1,
          "a member changed after it was stored");

    Pixel p = px(30, 60, 90);
    check("pixel_gray(30, 60, 90)", pixel_gray(&p) == 60, "want 60");
    p = px(255, 255, 254);
    check("pixel_gray rounds down", pixel_gray(&p) == 254, "(255 + 255 + 254) / 3 is 254");

    p = px(0, 100, 255);
    pixel_invert(&p);
    check("pixel_invert(0, 100, 255)", same(p, px(255, 155, 0)), "want 255, 155, 0");

    /* The fourth pixel is a fence: image_brighten is told n = 3 and must not touch it. */
    Pixel img[4] = {px(10, 20, 30), px(250, 0, 255), px(100, 100, 100), px(7, 7, 7)};
    image_brighten(img, 3, 10);
    check("image_brighten adds amount", same(img[0], px(20, 30, 40)) && same(img[2], px(110, 110, 110)),
          "pixel 0 should be 20, 30, 40 and pixel 2 should be 110, 110, 110");
    check("image_brighten stops at 255", same(img[1], px(255, 10, 255)), "pixel 1 should be 255, 10, 255");
    check("image_brighten stays inside n", same(img[3], px(7, 7, 7)), "the pixel after the n-th was changed");

    if (failures == 0) printf("All tests passed.\n");
    return failures == 0 ? 0 : 1;
}
