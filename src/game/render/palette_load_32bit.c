/* @unit 8c062660-8c062820 @fill NOP -round=zero -speed */
/* Loads 16-bit colours into the palettes as 32-bit ones. */
extern unsigned g_palette_active[2][1024], g_palette_dirty_banks;

/* Expands 15-bit colours to 32 bits in both tables and marks the blocks of 32 that changed. */
void palette_load_32bit(unsigned short *pixels, unsigned first, unsigned count, unsigned alpha)
{
    register unsigned short *source = pixels;
    register unsigned *to, *copy;
    register unsigned left;
    register unsigned i, high_alpha;
    register unsigned blue, color, green, red, alpha_bits;
    if (first > 1023)
        return;
    to = &g_palette_active[0][first];
    copy = to + 1024;
    high_alpha = alpha >> 16;
    if (high_alpha == 0) {
        for (left = count, i = first; left != 0 && i <= 1024; left--, i++) {
            color = *source++;
            if (color != 0) {
                red = (248 & color >> 8 << 1) + 7;
                green = (248 & color >> 2) + 7;
                blue = (248 & color << 3) + 7;
                color = (int)color >> 8;
                alpha_bits = color << 8;
                color = alpha_bits << 16 | red << 16 | green << 8 | blue;
            }
            *to++ = *copy++ = color;
        }
    } else {
        register unsigned j;
        alpha = (unsigned short)alpha;
        for (left = count, j = first; left != 0 && j <= 1024; left--, j++) {
            color = *source++;
            if (color != 0) {
                color |= alpha;
                red = (248 & color >> 8 << 1) + 7;
                green = (248 & color >> 2) + 7;
                blue = (248 & color << 3) + 7;
                color = (int)color >> 8;
                alpha_bits = color << 8;
                color = alpha_bits << 16 | red << 16 | green << 8 | blue;
            }
            *to++ = *copy++ = color;
        }
    }
    left = count - left;
    {
        register unsigned from, last, bit;
        from = first >> 5;
        last = ((first + left + 31) >> 5) - from;
        bit = 1 << from;
        for (; last > 0; last--, bit <<= 1)
            g_palette_dirty_banks |= bit;
    }
}
