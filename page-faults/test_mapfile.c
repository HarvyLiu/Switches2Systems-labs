/* test_mapfile: checks map_file() against sample.rgb, a missing file and an
   empty file. One line per test; exits 1 if any fails. */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "mapfile.h"

static int failed = 0;

static void check(const char *name, int ok, const char *detail) {
    if (ok) {
        printf("PASS  %s\n", name);
    } else {
        printf("FAIL  %s: %s\n", name, detail);
        failed++;
    }
}

/* The lowest free descriptor number (open gives the lowest one). */
static int next_fd(void) {
    int fd = open("/dev/null", O_RDONLY);
    if (fd >= 0) {
        close(fd);
    }
    return fd;
}

int main(void) {
    /* The whole file through stdio, to compare with. */
    unsigned char want[1024];
    FILE *f = fopen("sample.rgb", "rb");
    if (f == NULL) {
        perror("sample.rgb");
        return 2;
    }
    size_t want_n = fread(want, 1, sizeof want, f);
    fclose(f);

    int fd_before = next_fd();
    size_t size = 0;
    const unsigned char *data = map_file("sample.rgb", &size);
    int fd_after = next_fd();

    check("maps sample.rgb", data != NULL, "map_file returned NULL");
    if (data != NULL) {
        char detail[80];
        snprintf(detail, sizeof detail, "size is %zu, want %zu", size, want_n);
        check("sets the size to 768", size == want_n, detail);
        check("same bytes as fread", size == want_n && memcmp(data, want, want_n) == 0,
              "the mapped bytes differ from the file");
        check("closes the descriptor", fd_after == fd_before,
              "a descriptor is still open after map_file returned");
        unmap_file(data, size);
    }

    /* Measured again here, so a descriptor leaked on success is blamed only
       by "closes the descriptor" above. */
    int fd_fail_before = next_fd();
    size = 12345;
    check("a missing file gives NULL", map_file("no-such-file.rgb", &size) == NULL,
          "map_file did not return NULL");

    FILE *e = fopen("empty.bin", "wb");
    if (e != NULL) {
        fclose(e);
    }
    check("an empty file gives NULL", map_file("empty.bin", &size) == NULL,
          "map_file did not return NULL");
    remove("empty.bin");
    check("a failure leaves no descriptor open", next_fd() == fd_fail_before,
          "a descriptor is still open after a failed map_file");

    return failed ? 1 : 0;
}
