/* test_filter: checks scale_sum, both blurs and both rotations on a small
 * 37 x 23 picture, against reference pictures made by the course's own
 * solution (the .rgb files in tests). One line per test; exits 1 if any fails.
 * It checks that the pictures are right, not how fast they were made:
 * time that with make time-blur and make time-rotate. */
#include <stdio.h>
#include <string.h>

#include "filter.h"
#include "image.h"
#include "pattern.h"

#define W 37 /* not a multiple of any tile size, so the edge tiles are tested */
#define H 23

static int passed = 0;
static int failed = 0;

static void check(const char *name, int ok, const char *detail) {
  if (ok) {
    printf("PASS  %s\n", name);
    passed++;
  } else {
    printf("FAIL  %s: %s\n", name, detail);
    failed++;
  }
}

static void check_sum(int sum, fix scale, int want) {
  char name[64], detail[64];
  int got = scale_sum(sum, scale);
  snprintf(name, sizeof name, "scale_sum(%d, %d) is %d", sum, scale, want);
  snprintf(detail, sizeof detail, "got %d, want %d", got, want);
  check(name, got == want, detail);
}

/* Compare a picture with a reference, and say where the first difference is. */
static void check_picture(const char *name, const Image *got, const Image *want) {
  char detail[128] = "";
  int ok = want != NULL && got->width == want->width && got->height == want->height;
  if (ok) {
    size_t n = image_bytes(got->width, got->height);
    for (size_t i = 0; i < n; i++) {
      if (got->rgb[i] != want->rgb[i]) {
        size_t p = i / 3;
        snprintf(detail, sizeof detail, "pixel (%zu, %zu) differs from the reference, first at byte %zu",
                 p % (size_t)got->width, p / (size_t)got->width, i);
        ok = 0;
        break;
      }
    }
  } else {
    snprintf(detail, sizeof detail, "the reference picture is missing or has another size");
  }
  check(name, ok, detail);
}

int main(void) {
  check_sum(900, 320, 125);  /* nine bytes of 100, 1.25 times brighter */
  check_sum(900, 256, 100);  /* scale 1.0 is a plain average */
  check_sum(26, 320, 3);     /* one division: 26 * 320 / 2304 = 3.6, so 3 */
  check_sum(2295, 320, 255); /* 255 * 1.25 is too bright: stop at 255 */
  check_sum(0, 1024, 0);

  Image *in = image_pattern(W, H);
  Image *want_blur = image_load("tests/blur-37x23.rgb", W, H);
  Image *want_rot = image_load("tests/rotate-37x23.rgb", H, W);
  Image *out = image_new(W, H);
  Image *turned = image_new(H, W);
  if (in == NULL || out == NULL || turned == NULL) return 1;

  blur_columns(in, out, 320);
  check_picture("blur_columns matches the reference", out, want_blur);
  memset(out->rgb, 0, image_bytes(W, H));
  blur(in, out, 320);
  check_picture("blur matches the reference", out, want_blur);

  rotate(in, turned);
  check_picture("rotate matches the reference", turned, want_rot);
  int tiles[] = {1, 5, 8, 16, 64};
  for (size_t i = 0; i < sizeof tiles / sizeof tiles[0]; i++) {
    char name[64];
    memset(turned->rgb, 0, image_bytes(H, W));
    rotate_blocked(in, turned, tiles[i]);
    snprintf(name, sizeof name, "rotate_blocked with %d x %d tiles", tiles[i], tiles[i]);
    check_picture(name, turned, want_rot);
  }

  image_free(in);
  image_free(want_blur);
  image_free(want_rot);
  image_free(out);
  image_free(turned);
  printf("%d of %d passed\n", passed, passed + failed);
  if (passed + failed == 0 || failed) return 1;
  return 0;
}
