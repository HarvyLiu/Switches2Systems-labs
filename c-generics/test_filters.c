/* test_filters: checks the c-generics lab functions. Prints one line per test;
 * exits 1 if any fails. */
#include <stdio.h>
#include <string.h>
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

static int same(Pixel a, Pixel b) {
    return a.r == b.r && a.g == b.g && a.b == b.b;
}

/* Check one filter on one pixel and print got and want when they differ. */
static void check_pixel(const char *fname, Pixel (*fn)(Pixel), Pixel in, Pixel want) {
    char name[64];
    char why[96];
    Pixel got = fn(in);
    snprintf(name, sizeof name, "%s(%d,%d,%d)", fname, in.r, in.g, in.b);
    snprintf(why, sizeof why, "got (%d,%d,%d), want (%d,%d,%d)", got.r, got.g, got.b, want.r, want.g, want.b);
    check(name, same(got, want), why);
}

/* A filter that only this test knows: apply_to_pixels must call whatever it is given. */
static Pixel redden(Pixel p) {
    p.r = 255;
    return p;
}

int main(void) {
    check_pixel("invert", invert, (Pixel){10, 20, 30}, (Pixel){245, 235, 225});
    check_pixel("invert", invert, (Pixel){0, 255, 128}, (Pixel){255, 0, 127});
    check_pixel("grayscale", grayscale, (Pixel){255, 0, 0}, (Pixel){76, 76, 76});
    check_pixel("grayscale", grayscale, (Pixel){0, 255, 0}, (Pixel){149, 149, 149});
    check_pixel("threshold", threshold, (Pixel){128, 128, 128}, (Pixel){255, 255, 255});
    check_pixel("threshold", threshold, (Pixel){127, 127, 127}, (Pixel){0, 0, 0});

    /* apply_to_pixels: three pixels, with a fence pixel after them that must stay as it is. */
    Pixel img[4] = {{10, 20, 30}, {0, 0, 0}, {255, 255, 255}, {1, 2, 3}};
    apply_to_pixels(img, 3, invert);
    check("apply_to_pixels(invert) changes the pixels",
          same(img[0], (Pixel){245, 235, 225}) && same(img[1], (Pixel){255, 255, 255}) && same(img[2], (Pixel){0, 0, 0}),
          "the first three pixels are not inverted");
    check("apply_to_pixels stops after n pixels", same(img[3], (Pixel){1, 2, 3}), "the pixel after the first n was changed");
    apply_to_pixels(img, 2, redden);
    check("apply_to_pixels calls the function it is given",
          same(img[0], (Pixel){255, 235, 225}) && same(img[1], (Pixel){255, 255, 255}),
          "redden was not applied: do not hard-code invert");

    /* cmp_brightness: the sign says which pixel is darker. */
    Pixel dark = {0, 0, 0}, light = {255, 255, 255};
    check("cmp_brightness(dark, light) is negative", cmp_brightness(&dark, &light) < 0, "expected a negative number");
    check("cmp_brightness(light, dark) is positive", cmp_brightness(&light, &dark) > 0, "expected a positive number");
    check("cmp_brightness(p, p) is zero", cmp_brightness(&light, &light) == 0, "expected 0");
    Pixel tie_a = {0, 0, 88}, tie_b = {10, 10, 10}; /* both have brightness 10 */
    check("equal brightness is ordered by r, g, b", cmp_brightness(&tie_a, &tie_b) < 0 && cmp_brightness(&tie_b, &tie_a) > 0,
          "{0,0,88} and {10,10,10} both have brightness 10: {0,0,88} must come first");

    /* sort_by_brightness */
    Pixel row[7] = {{255, 255, 255}, {10, 10, 10}, {0, 255, 0}, {0, 0, 0}, {0, 0, 88}, {255, 0, 0}, {0, 0, 255}};
    Pixel want[7] = {{0, 0, 0}, {0, 0, 88}, {10, 10, 10}, {0, 0, 255}, {255, 0, 0}, {0, 255, 0}, {255, 255, 255}};
    sort_by_brightness(row, 7);
    check("sort_by_brightness: darkest to brightest", memcmp(row, want, sizeof row) == 0, "the row is not in brightness order");

    /* reverse_items works on any type, so it gets three. */
    int nums[5] = {1, 2, 3, 4, 5};
    reverse_items(nums, 5, sizeof nums[0]);
    check("reverse_items reverses ints", nums[0] == 5 && nums[1] == 4 && nums[2] == 3 && nums[3] == 2 && nums[4] == 1,
          "the ints are not reversed");
    Pixel px[3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
    reverse_items(px, 3, sizeof px[0]);
    check("reverse_items reverses pixels (3 bytes each)",
          same(px[0], (Pixel){7, 8, 9}) && same(px[1], (Pixel){4, 5, 6}) && same(px[2], (Pixel){1, 2, 3}),
          "the pixels are not reversed, or a pixel was torn apart");
    char word[6] = "abcde";
    reverse_items(word, 5, sizeof word[0]);
    check("reverse_items reverses chars", strcmp(word, "edcba") == 0, "expected \"edcba\"");
    int one[1] = {42};
    reverse_items(one, 1, sizeof one[0]);
    reverse_items(one, 0, sizeof one[0]);
    check("reverse_items leaves 1 or 0 items alone", one[0] == 42, "one[0] changed");

    if (failures == 0) printf("All tests passed.\n");
    return failures == 0 ? 0 : 1;
}
