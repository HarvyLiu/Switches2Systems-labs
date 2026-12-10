/* test_flist.c: the course's tests for flist.c (Part 41, free-space).
 *
 *   ./test_flist split|free|merge|best   one checkpoint's tests
 *   ./test_flist badfree|doublefree      a wrong fl_free (must stop at the
 *                                        assert; tests/check.sh checks that)
 *
 * Prints one PASS line per test and stops at the first FAIL (exit 1). After
 * every step it also checks the whole region itself, reading the nodes and
 * headers directly: every free chunk inside the region, 16-aligned, at least
 * FL_MIN_CHUNK bytes, in address order, not overlapping (and with
 * coalescing, not touching); every chunk handed out with its header intact;
 * free and handed-out chunks adding up to the region's size. Built with
 * AddressSanitizer and UBSan, so a stray pointer stops the run with a
 * report. */
#include "flist.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static _Alignas(16) unsigned char heap[4096];
static size_t region;           /* bytes handed to fl_init */
static int coalescing;
static const char *cp_name;     /* "split", "free", ... */
static int cp_num;

/* The pointers handed out and not freed yet, with the n asked for. */
#define MAXLIVE 512
static unsigned char *live[MAXLIVE];
static size_t asked[MAXLIVE];
static int nlive;
static unsigned serial;     /* fills each payload with its own byte */

static void fail(const char *who, const char *test, const char *fmt, ...) {
    printf("FAIL  %s: %s: ", cp_name, test);
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf(" (checkpoint %d, %s)\n", cp_num, who);
    exit(1);
}

static void pass(const char *test) {
    printf("PASS  %s: %s\n", cp_name, test);
}

static void start(enum fl_policy pol, int co, size_t size) {
    memset(heap, 0xA5, sizeof heap);
    region = size;
    coalescing = co;
    nlive = 0;
    fl_init(heap, size, pol, co);
}

static long off(const void *p) {
    return p ? (long)((const unsigned char *)p - heap) : -1;
}

/* p as an offset, or "NULL" (four buffers, so one printf can show four). */
static const char *show(const void *p) {
    static char bufs[4][24];
    static int k;
    char *s = bufs[k++ % 4];
    if (p == NULL) snprintf(s, sizeof bufs[0], "NULL");
    else snprintf(s, sizeof bufs[0], "%ld", off(p));
    return s;
}

/* The free list as fl_print shows it, read through fl_head and the nodes. */
static const char *list(void) {
    static char buf[2048];
    size_t len = 0;
    int k = 0;
    buf[len++] = '[';
    for (node_t *c = fl_head(); c != NULL && k < 300; c = c->next, k++) {
        long o = (long)((unsigned char *)c - heap);
        if (o < 0 || (size_t)o >= region) {
            snprintf(buf + len, sizeof buf - len, "%sa node outside the region]", k ? " " : "");
            return buf;
        }
        len += (size_t)snprintf(buf + len, sizeof buf - len, "%s%ld:%zu", k ? " " : "", o, c->size);
        if (len > sizeof buf - 64) break;
    }
    snprintf(buf + len, sizeof buf - len, "%s]", k >= 300 ? " ..." : "");
    return buf;
}

/* Checks the whole region (see the comment at the top). */
static void check_region(const char *who, const char *test) {
    size_t free_total = 0;
    long end_prev = -1;
    int k = 0;
    for (node_t *c = fl_head(); c != NULL; c = c->next, k++) {
        long o = (long)((unsigned char *)c - heap);
        if (k > 300) fail(who, test, "the free list does not end (a loop?)");
        if (o < 0 || (size_t)o >= region) fail(who, test, "a free chunk at offset %ld, outside the region", o);
        if (o % 16 != 0) fail(who, test, "a free chunk at offset %ld, not a multiple of 16", o);
        if (c->size < FL_MIN_CHUNK || c->size % 16 != 0)
            fail(who, test, "the free chunk at %ld has size %zu (sizes are multiples of 16, at least %d); list %s",
                 o, c->size, FL_MIN_CHUNK, list());
        if (c->size > region - (size_t)o) fail(who, test, "the free chunk at %ld (size %zu) runs past the region's end", o, c->size);
        if (o < end_prev) fail(who, test, "the free list is not in address order, or two free chunks overlap: %s", list());
        if (coalescing && o == end_prev) fail(who, test, "two free chunks touch, but they should have merged: %s", list());
        end_prev = o + (long)c->size;
        free_total += c->size;
    }
    size_t used_total = 0;
    for (int i = 0; i < nlive; i++) {
        header_t *h = (header_t *)live[i] - 1;
        long o = off(h);
        if (h->magic != FL_MAGIC) fail(who, test, "the header at offset %ld lost its FL_MAGIC", o);
        if (h->size % 16 != 0 || h->size < sizeof(header_t) + asked[i] || h->size > region - (size_t)o)
            fail(who, test, "the header at offset %ld says size %zu, for fl_alloc(%zu)", o, h->size, asked[i]);
        for (node_t *c = fl_head(); c != NULL; c = c->next) {
            long co = off(c);
            if (co < o + (long)h->size && o < co + (long)c->size)
                fail(who, test, "the chunk handed out at offset %ld (size %zu) overlaps the free chunk %ld:%zu", o, h->size, co, c->size);
        }
        used_total += h->size;
    }
    if (free_total + used_total != region)
        fail(who, test, "free chunks (%zu bytes) and chunks handed out (%zu bytes) do not add up to the region's %zu bytes; list %s",
             free_total, used_total, region, list());
}

/* fl_alloc(n), with the result remembered and its payload filled. */
static unsigned char *A(size_t n) {
    unsigned char *p = fl_alloc(n);
    if (p != NULL) {
        if (off(p) < 16 || n > region || (size_t)off(p) > region - n || off(p) % 16 != 0)
            fail("fl_alloc", "fl_alloc's pointer", "fl_alloc(%zu) returned offset %ld: not 16-aligned or not inside the region", n, off(p));
        if (nlive == MAXLIVE) { printf("test error: too many live blocks\n"); exit(2); }
        live[nlive] = p;
        asked[nlive++] = n;
        memset(p, (int)(++serial & 0xff), n);
    }
    return p;
}

/* fl_free(p), forgetting p. */
static void F(unsigned char *p) {
    for (int i = 0; i < nlive; i++) {
        if (live[i] == p) {
            live[i] = live[--nlive];
            asked[i] = asked[nlive];
            break;
        }
    }
    fl_free(p);
}

static void want_list(const char *who, const char *test, const char *want) {
    if (strcmp(list(), want) != 0) fail(who, test, "the free list is %s, want %s", list(), want);
    check_region(who, test);
}

static void want_off(const char *who, const char *test, const void *p, long want) {
    if (off(p) != want) {
        if (want < 0) fail(who, test, "got offset %ld, want NULL", off(p));
        if (p == NULL) fail(who, test, "got NULL, want offset %ld", want);
        fail(who, test, "got offset %ld, want %ld", off(p), want);
    }
}

/* Three fl_alloc(100), as in OSTEP's Figure 17.4, made 64-bit. */
static void three(unsigned char **a, unsigned char **b, unsigned char **c) {
    *a = A(100);
    *b = A(100);
    *c = A(100);
}

/* A long, fixed run of fl_alloc and fl_free, checking everything after each
 * step and that no payload was written over. */
static void stress(const char *who, const char *test, enum fl_policy pol, int co) {
    start(pol, co, sizeof heap);
    unsigned x = 12345;
    int nulls = 0;
    for (int step = 0; step < 3000; step++) {
        x = x * 1103515245u + 12345u;
        unsigned r = (x >> 16) & 0x7fff;
        if (nlive == 0 || (nlive < 60 && r % 100 < 55)) {
            size_t n = 1 + (r * 7u) % 300;
            if (A(n) == NULL) nulls++;
        } else {
            int i = (int)(r % (unsigned)nlive);
            unsigned char *p = live[i];
            for (size_t j = 0; j < asked[i]; j++) {
                if (p[j] != p[0]) fail(who, test, "step %d: the payload at offset %ld changed while it was handed out", step, off(p));
            }
            F(p);
        }
        check_region(who, test);
    }
    while (nlive > 0) F(live[0]);
    check_region(who, test);
    if (co && strcmp(list(), "[0:4096]") != 0) fail(who, test, "after freeing everything the list is %s, want [0:4096]", list());
    if (nulls > 2900) fail(who, test, "fl_alloc returned NULL %d times", nulls);
}

static void cp_split(void) {
    unsigned char *a, *b, *c;
    start(FL_FIRST, 0, 4096);
    want_list("fl_init", "fl_init makes one free chunk", "[0:4096]");
    pass("fl_init makes one free chunk [0:4096]");
    three(&a, &b, &c);
    if (off(a) != 16 || off(b) != 144 || off(c) != 272)
        fail("fl_alloc", "three fl_alloc(100)", "got %s %s %s, want offsets 16 144 272", show(a), show(b), show(c));
    pass("three fl_alloc(100) return offsets 16 144 272");
    want_list("fl_alloc", "after three fl_alloc(100)", "[384:3712]");
    pass("after them the free list is [384:3712]");
    header_t *h = (header_t *)b - 1;
    if (h->size != 128 || h->magic != FL_MAGIC)
        fail("fl_alloc", "the second block's header", "size %zu, magic 0x%zx; want 128 and FL_MAGIC", h->size, h->magic);
    pass("each header holds the chunk's size (128) and FL_MAGIC");

    start(FL_FIRST, 0, 4096);
    a = A(1);
    want_off("fl_alloc", "fl_alloc(1)", a, 16);
    want_list("fl_alloc", "fl_alloc(1) takes a 32-byte chunk", "[32:4064]");
    b = A(16);
    want_off("fl_alloc", "then fl_alloc(16)", b, 48);
    c = A(17);
    want_off("fl_alloc", "then fl_alloc(17)", c, 80);
    want_list("fl_alloc", "fl_alloc(16) takes 32 bytes, fl_alloc(17) 48", "[112:3984]");
    pass("sizes round up to 16, plus the 16-byte header: 1 -> 32, 16 -> 32, 17 -> 48");

    start(FL_FIRST, 0, 160);
    a = A(100);
    want_off("fl_alloc", "fl_alloc(100) from a 160-byte region", a, 16);
    want_list("fl_alloc", "a rest of 32 bytes is split off", "[128:32]");
    pass("a rest of FL_MIN_CHUNK (32) bytes stays on the list");

    start(FL_FIRST, 0, 144);
    a = A(100);
    want_off("fl_alloc", "fl_alloc(100) from a 144-byte region", a, 16);
    want_list("fl_alloc", "a rest of 16 bytes is too small to split", "[]");
    h = (header_t *)a - 1;
    if (h->size != 144) fail("fl_alloc", "a rest of 16 bytes is too small to split", "the header says size %zu, want 144 (the whole chunk)", h->size);
    pass("a rest smaller than FL_MIN_CHUNK is handed out with the chunk: size 144");

    start(FL_FIRST, 0, 4096);
    a = A(4081);
    want_off("fl_alloc", "fl_alloc(4081) needs 4112 bytes", a, -1);
    want_list("fl_alloc", "a request that fits nowhere changes nothing", "[0:4096]");
    a = A(4080);
    want_off("fl_alloc", "fl_alloc(4080) needs exactly 4096 bytes", a, 16);
    want_list("fl_alloc", "an exact fit takes the chunk off the list", "[]");
    b = A(1);
    want_off("fl_alloc", "fl_alloc(1) with an empty list", b, -1);
    pass("a request that fits nowhere returns NULL; an exact fit empties the list");

    start(FL_FIRST, 0, 4096);
    a = A(0);
    want_off("fl_alloc", "fl_alloc(0)", a, -1);
    a = A(SIZE_MAX);
    want_off("fl_alloc", "fl_alloc(SIZE_MAX)", a, -1);
    a = A(SIZE_MAX - 15);
    want_off("fl_alloc", "fl_alloc(SIZE_MAX - 15)", a, -1);
    want_list("fl_alloc", "fl_alloc(0) and huge requests change nothing", "[0:4096]");
    pass("fl_alloc(0) and huge requests return NULL (no n + 15 that wraps around)");
}

static void cp_free(void) {
    unsigned char *a, *b, *c, *d;
    start(FL_FIRST, 0, 4096);
    three(&a, &b, &c);
    F(b);
    want_list("fl_free", "free the middle block", "[128:128 384:3712]");
    pass("free the middle block: [128:128 384:3712]");
    F(a);
    want_list("fl_free", "then free the first", "[0:128 128:128 384:3712]");
    pass("then the first, in address order: [0:128 128:128 384:3712]");
    F(c);
    want_list("fl_free", "then free the last", "[0:128 128:128 256:128 384:3712]");
    pass("then the last: [0:128 128:128 256:128 384:3712]");
    d = A(300);
    want_off("fl_alloc", "fl_alloc(300) after the three frees", d, 400);
    want_list("fl_alloc", "fl_alloc(300) after the three frees", "[0:128 128:128 256:128 704:3392]");
    pass("without coalescing, fl_alloc(300) finds room only at 400");
    fl_free(NULL);
    want_list("fl_free", "fl_free(NULL)", "[0:128 128:128 256:128 704:3392]");
    pass("fl_free(NULL) does nothing");

    start(FL_FIRST, 0, 4096);
    a = A(100);
    b = A(200);
    c = A(100);
    d = A(100);
    F(b);
    F(d);
    want_list("fl_free", "free a 224-byte and a 128-byte chunk", "[128:224 480:128 608:3488]");
    a = A(100);
    want_off("fl_alloc", "first fit: fl_alloc(100) from [128:224 480:128 608:3488]", a, 144);
    want_list("fl_alloc", "first fit splits the first chunk that fits", "[256:96 480:128 608:3488]");
    pass("first fit takes the first chunk that fits (not the smallest) and splits it");

    start(FL_FIRST, 0, 128);
    a = A(100);
    want_list("fl_alloc", "fl_alloc(100) fills a 128-byte region", "[]");
    F(a);
    want_list("fl_free", "free into an empty list", "[0:128]");
    pass("free into an empty list: [0:128]");

    stress("fl_free", "3000 fl_alloc and fl_free, first fit, no coalescing", FL_FIRST, 0);
    pass("3000 fl_alloc and fl_free calls, first fit, no coalescing: the region stays whole");
}

static void cp_merge(void) {
    unsigned char *a, *b, *c, *d;
    start(FL_FIRST, 1, 4096);
    three(&a, &b, &c);
    F(b);
    want_list("fl_free", "coalescing: free the middle block (no free neighbor)", "[128:128 384:3712]");
    pass("free the middle block, no free neighbor: [128:128 384:3712]");
    F(a);
    want_list("fl_free", "coalescing: then free the first (merges with the chunk after it)", "[0:256 384:3712]");
    pass("then the first merges with the chunk after it: [0:256 384:3712]");
    F(c);
    want_list("fl_free", "coalescing: then free the last (merges on both sides)", "[0:4096]");
    pass("then the last merges on both sides: [0:4096]");
    d = A(300);
    want_off("fl_alloc", "coalescing: fl_alloc(300) after the three frees", d, 16);
    want_list("fl_alloc", "coalescing: fl_alloc(300) after the three frees", "[320:3776]");
    pass("with coalescing, fl_alloc(300) gets offset 16: [320:3776]");

    start(FL_FIRST, 1, 4096);
    three(&a, &b, &c);
    F(a);
    F(b);
    want_list("fl_free", "free the first, then the second (merges with the chunk before it)", "[0:256 384:3712]");
    pass("a freed chunk merges with the free chunk before it: [0:256 384:3712]");

    start(FL_FIRST, 1, 4096);
    three(&a, &b, &c);
    F(c);
    want_list("fl_free", "free the last block (merges with the free rest after it)", "[256:3840]");
    F(a);
    want_list("fl_free", "then the first (no free neighbor)", "[0:128 256:3840]");
    F(b);
    want_list("fl_free", "then the middle (merges on both sides)", "[0:4096]");
    pass("free last, first, middle: [256:3840], [0:128 256:3840], [0:4096]");

    stress("fl_free", "3000 fl_alloc and fl_free, first fit, coalescing", FL_FIRST, 1);
    pass("3000 fl_alloc and fl_free calls with coalescing: no two free chunks touch, and all freed is [0:4096]");
}

/* The course's case where best fit fails (OSTEP's rules) and first fit
 * does not, in 16-byte units: chunks of 20 and 15 units free, requests of 12, 8 and 15. */
static void setup_c(enum fl_policy pol) {
    start(pol, 0, 720);
    unsigned char *p0 = A(304), *p1 = A(64), *p2 = A(224), *p3 = A(64);
    if (off(p0) != 16 || off(p1) != 336 || off(p2) != 416 || off(p3) != 656)
        fail("fl_alloc", "the set-up fl_alloc(304, 64, 224, 64)", "got %s %s %s %s, want offsets 16 336 416 656", show(p0), show(p1), show(p2), show(p3));
    F(p0);
    F(p2);
    want_list("fl_free", "the set-up", "[0:320 400:240]");
}

static void cp_best(void) {
    unsigned char *a, *b, *c, *d, *e;
    setup_c(FL_FIRST);
    a = A(176);
    b = A(112);
    c = A(224);
    if (off(a) != 16 || off(b) != 208 || off(c) != 416)
        fail("fl_alloc", "first fit: fl_alloc(176, 112, 224) from [0:320 400:240]", "got %s %s %s, want offsets 16 208 416", show(a), show(b), show(c));
    want_list("fl_alloc", "first fit: fl_alloc(176, 112, 224)", "[]");
    pass("first fit: 176, 112, 224 from [0:320 400:240] all succeed (16 208 416)");

    setup_c(FL_BEST);
    a = A(176);
    want_off("fl_alloc", "best fit: fl_alloc(176) from [0:320 400:240]", a, 416);
    want_list("fl_alloc", "best fit: fl_alloc(176)", "[0:320 592:48]");
    b = A(112);
    want_off("fl_alloc", "best fit: then fl_alloc(112)", b, 16);
    want_list("fl_alloc", "best fit: then fl_alloc(112)", "[128:192 592:48]");
    c = A(224);
    want_off("fl_alloc", "best fit: then fl_alloc(224)", c, -1);
    want_list("fl_alloc", "best fit: then fl_alloc(224)", "[128:192 592:48]");
    pass("best fit: 176 -> 416, 112 -> 16, 224 -> NULL (240 bytes free, the largest chunk 192)");

    setup_c(FL_FIRST);
    a = A(224);
    b = A(304);
    if (off(a) != 16 || b != NULL)
        fail("fl_alloc", "first fit: fl_alloc(224, 304) from [0:320 400:240]", "got %s %s, want offset 16, then NULL", show(a), show(b));
    setup_c(FL_BEST);
    a = A(224);
    b = A(304);
    if (off(a) != 416 || off(b) != 16)
        fail("fl_alloc", "best fit: fl_alloc(224, 304) from [0:320 400:240]", "got %s %s, want offsets 416 16", show(a), show(b));
    want_list("fl_alloc", "best fit: fl_alloc(224, 304)", "[]");
    pass("the other way round, 224 then 304: first fit fails, best fit takes both exactly");

    start(FL_BEST, 0, 4096);
    a = A(100);
    b = A(100);
    c = A(100);
    d = A(100);
    e = A(100);
    (void)a; (void)c; (void)e;
    F(b);
    F(d);
    want_list("fl_free", "best fit: two free 128-byte chunks", "[128:128 384:128 640:3456]");
    a = A(100);
    want_off("fl_alloc", "best fit: fl_alloc(100) with two equal best chunks", a, 144);
    pass("best fit takes the first of two equal chunks");

    stress("fl_alloc", "3000 fl_alloc and fl_free, best fit, coalescing", FL_BEST, 1);
    pass("3000 fl_alloc and fl_free calls, best fit with coalescing: the region stays whole");
}

int main(int argc, char **argv) {
    const char *cp = argc > 1 ? argv[1] : "";
    if (strcmp(cp, "badfree") == 0 || strcmp(cp, "doublefree") == 0) {
        cp_name = "free";
        cp_num = 2;
        start(FL_FIRST, 0, 4096);
        unsigned char *a = A(100), *b = A(100);
        (void)b;
        if (a == NULL) fail("fl_alloc", cp, "fl_alloc(100) returned NULL");
        if (strcmp(cp, "badfree") == 0) {
            fl_free(a + 32);
            fail("fl_free", "fl_free(p + 32), a pointer fl_alloc never returned", "the program went on: assert the magic in fl_free");
        }
        fl_free(a);
        fl_free(a);
        fail("fl_free", "fl_free(p) twice", "the program went on: assert the magic in fl_free");
    }
    static const struct { const char *name; void (*run)(void); } cps[] = {
        {"split", cp_split}, {"free", cp_free}, {"merge", cp_merge}, {"best", cp_best},
    };
    for (int i = 0; i < 4; i++) {
        if (strcmp(cp, cps[i].name) == 0) {
            cp_name = cps[i].name;
            cp_num = i + 1;
            cps[i].run();
            return 0;
        }
    }
    fprintf(stderr, "usage: %s split|free|merge|best|badfree|doublefree\n", argv[0]);
    return 2;
}
