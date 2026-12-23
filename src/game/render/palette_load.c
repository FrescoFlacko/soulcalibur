/* @unit 8c062518-8c062660 -round=zero -speed */
typedef struct {
    char unk_00[28];
    short w, h;
    unsigned short pixels[1];
} Image;
extern unsigned g_palette_active[2][1024];
extern unsigned g_palette_dirty_banks;

/* Clears the pixels that are only the transparency bit. */
void texture_clear_transparent_pixels(Image *image)
{
    unsigned short *p = image->pixels;
    unsigned n = (unsigned short)image->w * (unsigned short)image->h;
    while (n != 0) {
        if (*p == 0x8000) *p = 0;
        p++;
        n--;
    }
}

/* Loads a palette into both tables and marks the blocks of 32 that changed. */
void palette_load(unsigned short *pixels, unsigned start, unsigned count, unsigned flags)
{
    register unsigned short *src = pixels;
    register unsigned *d, *copy;
    register unsigned n;
    register unsigned i, hi;
    if (start > 1023) return;
    d = &g_palette_active[0][start]; copy = d + 1024;
    hi = flags >> 16;
    if (hi == 0) {
        for (n = count, i = start; n > 0 && i < 1024; n--, i++) {
            *d++ = *copy++ = *src++;
        }
    } else {
        register unsigned j, c;
        flags = (unsigned short)flags;
        for (n = count, j = start; n != 0 && j < 1024; n--, j++) {
            c = *src++;
            if (c != 0) c |= flags;
            *d++ = *copy++ = c;
        }
    }
    n = count - n;
    {
        register unsigned first, last, bit;
        first = start >> 5; last = ((start + n + 31) >> 5) - first; bit = 1 << first;
        for (; last > 0; last--, bit <<= 1) g_palette_dirty_banks |= bit;
    }
}
