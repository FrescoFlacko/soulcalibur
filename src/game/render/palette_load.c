/* @unit 8c062518-8c062660 -round=zero -speed */
/* Loads 16-bit colours into the palettes. */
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
    unsigned short *pixel = image->pixels;
    unsigned left = (unsigned short)image->w * (unsigned short)image->h;
    while (left != 0) {
        if (*pixel == 0x8000)
            *pixel = 0;
        pixel++;
        left--;
    }
}

/* Loads a palette into both tables and marks the blocks of 32 that changed. */
void palette_load(unsigned short *pixels, unsigned start, unsigned count, unsigned flags)
{
    register unsigned short *source = pixels;
    register unsigned *to, *copy;
    register unsigned left;
    register unsigned i, high_flags;
    if (start > 1023)
        return;
    to = &g_palette_active[0][start];
    copy = to + 1024;
    high_flags = flags >> 16;
    if (high_flags == 0) {
        for (left = count, i = start; left > 0 && i < 1024; left--, i++) {
            *to++ = *copy++ = *source++;
        }
    } else {
        register unsigned j, color;
        flags = (unsigned short)flags;
        for (left = count, j = start; left != 0 && j < 1024; left--, j++) {
            color = *source++;
            if (color != 0)
                color |= flags;
            *to++ = *copy++ = color;
        }
    }
    left = count - left;
    {
        register unsigned first, last, bit;
        first = start >> 5;
        last = ((start + left + 31) >> 5) - first;
        bit = 1 << first;
        for (; last > 0; last--, bit <<= 1)
            g_palette_dirty_banks |= bit;
    }
}
