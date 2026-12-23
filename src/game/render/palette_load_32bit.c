/* @unit 8c062660-8c062820 @fill NOP -round=zero -speed */
extern unsigned g_palette_active[2][1024], g_palette_dirty_banks;

/* Expands 15-bit colours to 32 bits in both tables and marks the blocks of 32 that changed. */
void palette_load_32bit(unsigned short *pixels, unsigned first, unsigned count, unsigned alpha)
{
    register unsigned short *src = pixels;
    register unsigned *d, *copy;
    register unsigned n;
    register unsigned i, hi;
    register unsigned b, c, g, r, a;
    if (first > 1023) return;
    d = &g_palette_active[0][first]; copy = d + 1024;
    hi = alpha >> 16;
    if (hi == 0) {
        for (n = count, i = first; n != 0 && i <= 1024; n--, i++) {
            c = *src++;
            if (c != 0) {
                r = (248 & c >> 8 << 1) + 7;
                g = (248 & c >> 2) + 7;
                b = (248 & c << 3) + 7;
                c = (int)c >> 8; a = c << 8;
                c = a << 16 | r << 16 | g << 8 | b;
            }
            *d++ = *copy++ = c;
        }
    } else {
        register unsigned j;
        alpha = (unsigned short)alpha;
        for (n = count, j = first; n != 0 && j <= 1024; n--, j++) {
            c = *src++;
            if (c != 0) {
                c |= alpha;
                r = (248 & c >> 8 << 1) + 7;
                g = (248 & c >> 2) + 7;
                b = (248 & c << 3) + 7;
                c = (int)c >> 8; a = c << 8;
                c = a << 16 | r << 16 | g << 8 | b;
            }
            *d++ = *copy++ = c;
        }
    }
    n = count - n;
    {
        register unsigned from, last, bit;
        from = first >> 5; last = ((first + n + 31) >> 5) - from; bit = 1 << from;
        for (; last > 0; last--, bit <<= 1) g_palette_dirty_banks |= bit;
    }
}
