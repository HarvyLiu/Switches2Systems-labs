/* test_files: checks image_load() and image_save(). One line per test; exits 1 if any fails. */
#include <stdio.h>
#include <string.h>

#include "image.h"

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

/* Write n bytes to path (test helper, with no checks). */
static void write_file(const char *path, const unsigned char *data, size_t n) {
  FILE *f = fopen(path, "wb");
  fwrite(data, 1, n, f);
  fclose(f);
}

int main(void) {
  unsigned char bytes[IMG_W * IMG_H * 3 + 1];
  for (size_t i = 0; i < sizeof bytes; i++) bytes[i] = (unsigned char)(i * 7 + 3);

  /* loading */
  Image *img = image_load("sample.rgb", IMG_W, IMG_H);
  check("load sample.rgb", img != NULL, "got NULL");
  if (img != NULL) {
    check("load: width and height", img->width == IMG_W && img->height == IMG_H, "wrong size in the Image");
    check("load: first pixel is 20 30 60", img->rgb[0] == 0x20 && img->rgb[1] == 0x30 && img->rgb[2] == 0x60, "the first three bytes are wrong");
    size_t last = image_bytes(IMG_W, IMG_H) - 3;
    check("load: last pixel is 28 60 28", img->rgb[last] == 0x28 && img->rgb[last + 1] == 0x60 && img->rgb[last + 2] == 0x28, "the last three bytes are wrong");
    image_free(img);
  }

  check("load: missing file gives NULL", image_load("no-such-file.rgb", IMG_W, IMG_H) == NULL, "should be NULL");

  write_file("short.rgb", bytes, image_bytes(IMG_W, IMG_H) - 1);
  check("load: one byte short gives NULL", image_load("short.rgb", IMG_W, IMG_H) == NULL, "should be NULL");

  write_file("empty.rgb", bytes, 0);
  check("load: empty file gives NULL", image_load("empty.rgb", IMG_W, IMG_H) == NULL, "should be NULL");

  write_file("exact.rgb", bytes, image_bytes(IMG_W, IMG_H));
  img = image_load("exact.rgb", IMG_W, IMG_H);
  check("load: exact size works", img != NULL && memcmp(img->rgb, bytes, image_bytes(IMG_W, IMG_H)) == 0, "the bytes differ from the file");

  /* saving */
  if (img != NULL) {
    check("save: returns 0", image_save(img, "saved.rgb") == 0, "should return 0");
    Image *again = image_load("saved.rgb", IMG_W, IMG_H);
    check("save: file loads back the same", again != NULL && memcmp(again->rgb, img->rgb, image_bytes(IMG_W, IMG_H)) == 0, "the saved bytes differ");
    image_free(again);
    check("save: folder that does not exist gives -1", image_save(img, "no-such-folder/out.rgb") == -1, "should return -1");
  }
  image_free(img);

  /* brightening is given, but check it with a loaded file */
  img = image_load("sample.rgb", IMG_W, IMG_H);
  if (img != NULL) {
    image_brighten(img, 64);
    check("brighten: sky pixel 20 30 60 -> 60 70 a0", img->rgb[0] == 0x60 && img->rgb[1] == 0x70 && img->rgb[2] == 0xa0, "wrong bytes");
    size_t sun = ((size_t)3 * IMG_W + 12) * 3;
    check("brighten: sun pixel stops at ff", img->rgb[sun] == 0xff && img->rgb[sun + 1] == 0xff && img->rgb[sun + 2] == 0x70, "wrong bytes");
    image_free(img);
  }

  remove("short.rgb");
  remove("empty.rgb");
  remove("exact.rgb");
  remove("saved.rgb");

  printf("%d of %d passed\n", passed, passed + failed);
  if (passed + failed == 0 || failed) return 1;
  return 0;
}
