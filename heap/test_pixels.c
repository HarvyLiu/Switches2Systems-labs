/* test_pixels: checks pixel_new, pixel_mix and pixel_free. Prints one line
 * per test; exits 1 if any fails. Built with AddressSanitizer, so a leak, a
 * use after free or a double free in your code stops the run with a report. */
#include <stdio.h>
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

int main(void) {
    Pixel *orange = pixel_new(255, 128, 0);
    check("pixel_new returns a pixel", orange != NULL, "got NULL");
    if (orange != NULL) {
        check("pixel_new stores red, green, blue",
              orange->r == 255 && orange->g == 128 && orange->b == 0,
              "the channels are not 255, 128, 0");
    }

    Pixel *blue = pixel_new(0, 0, 255);
    check("a second pixel is a different block", blue != NULL && blue != orange,
          "got NULL, or the same address as the first pixel");

    Pixel *mixed = NULL;
    if (orange != NULL && blue != NULL) mixed = pixel_mix(orange, blue);
    check("pixel_mix returns a new pixel", mixed != NULL && mixed != orange && mixed != blue,
          "got NULL, or one of the two inputs");
    if (mixed != NULL) {
        check("pixel_mix averages each channel", mixed->r == 127 && mixed->g == 64 && mixed->b == 127,
              "expected 127, 64, 127");
    }
    if (orange != NULL) {
        check("pixel_mix leaves its inputs alone", orange->r == 255 && orange->g == 128 && orange->b == 0,
              "the first input changed");
    }

    pixel_free(mixed);
    pixel_free(blue);
    pixel_free(orange);
    pixel_free(NULL);
    check("pixel_free(NULL) does nothing", 1, "");

    if (failures == 0) printf("All tests passed.\n");
    return failures == 0 ? 0 : 1;
}
