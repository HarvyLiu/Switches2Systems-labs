/* pixel.h: three small functions that put pixels on the heap, for the heap lab. */
#ifndef PIXEL_H
#define PIXEL_H

typedef struct {
    unsigned char r, g, b;
} Pixel;

/* A new pixel on the heap holding r, g and b. Returns NULL when malloc
 * says there is no memory. The caller frees it with pixel_free. */
Pixel *pixel_new(unsigned char r, unsigned char g, unsigned char b);

/* A new pixel on the heap whose channels are the averages of a and b
 * (round down). Neither a nor b is changed or freed. Returns NULL when
 * malloc says there is no memory. */
Pixel *pixel_mix(const Pixel *a, const Pixel *b);

/* Give p back to the heap. Freeing NULL does nothing. */
void pixel_free(Pixel *p);

#endif
