/* @unit 8c0628e0-8c062e20 @fill NOP -round=zero -speed */
extern unsigned g_palette_active[2][1024];

/* Moves palette entries away from (or towards) a colour, which is a palette entry when below 128.
   What overflows in one channel is shared with the other two. */
void palette_shift_from_color(unsigned start, int count, unsigned color, float level)
{
    register unsigned *d, *s;
    float br, bg, bb;
    unsigned c;
    if (start >= 1024) return;
    if (count <= 0) return;
    if (0) c = count; /* SHC regalloc barrier */
    d = g_palette_active[0] + start; s = d + 1024;
    if (color < 128) {
        c = s[color];
        br = c >> 7 & 248; if (br > 0.0f) br += 7.0f;
        bg = c >> 2 & 248; if (bg > 0.0f) bg += 7.0f;
        bb = c << 3 & 248; if (bb > 0.0f) bb += 7.0f;
    } else {
        br = color >> 16 & 255;
        bg = color >> 8 & 255;
        bb = color & 255;
    }
    for (; count > 0; count--) {
        float r, g, b, eb, eg, er; unsigned x, y, z, c;
        c = *s++;
        r = c >> 7 & 248; if (r > 0.0f) r += 7.0f;
        g = c >> 2 & 248; if (g > 0.0f) g += 7.0f;
        b = c << 3 & 248; if (b > 0.0f) b += 7.0f; c &= 0x8000;
        er = eg = eb = 0.0f;
        r += (r - br) * level;
        g += (g - bg) * level;
        b += (b - bb) * level;
        if (r < 0.0f) { float v = r; float *p = &eg, *q = &eb; *p += v; *q += v; }
        else if (r > 252.0f) { float v = r; float *p, *q; v -= 252.0f; p = &eg; q = &eb; *p += v; *q += v; }
        if (g < 0.0f) { float v = g; float *p = &er, *q = &eb; *p += v; *q += v; }
        else if (g > 252.0f) { float v = g; float *p, *q; v -= 252.0f; p = &er; q = &eb; *p += v; *q += v; }
        if (b < 0.0f) { float v = b; float *p = &eg, *q = &er; *p += v; *q += v; }
        else if (b > 252.0f) { float v = b; float *p, *q; v -= 252.0f; p = &eg; q = &er; *p += v; *q += v; }
        r += er; g += eg; b += eb;
        if (r < 0.0f) r = 0.0f; else if (r > 252.0f) r = 252.0f;
        if (g < 0.0f) g = 0.0f; else if (g > 252.0f) g = 252.0f;
        if (b < 0.0f) b = 0.0f; else if (b > 252.0f) b = 252.0f;
        x = r * 0.125f + 0.49f; y = g * 0.125f + 0.49f; z = b * 0.125f + 0.49f;
        *d++ = x << 10 | y << 5 | z | c;
    }
}

/* Darkens palette entries for levels up to 256 and lightens them above that. */
void palette_set_brightness(unsigned start, int count, unsigned level)
{
    register unsigned *s, *d;
    if (start >= 1024) return;
    if (count <= 0) return;
    if (level > 512) return;
    d = g_palette_active[0] + start; s = d + 1024;
    if (level <= 256) {
        for (; count != 0; count--) {
            register unsigned r, g, b, c;
            c = *s++;
            if (c != 0) {
                r = c & 0x7c00; g = c & 0x3e0; b = c & 31;
                c &= 0x8000; r *= level; g *= level; r >>= 8; r &= 0x7c00; g >>= 8; b *= level; g &= 0x3e0; b >>= 8; b &= 31;
                *d = r | g | b | c;
            } else *d = 0;
            d++;
        }
    } else {
        level -= 256;
        for (; count != 0; count--) {
            register unsigned r, g, b, c, x, y;
            if ((c = *s++) != 0) {
                r = c & 0x7c00; b = c; b = b & 31; g = c & 0x3e0; x = 0x7c00 - r; x *= level; x >>= 8; x &= 0x7c00; y = (0x3e0 - g) * level; y >>= 8; r += x; y &= 0x3e0; x = (31 - b) * level; x = x >> 8 & 31; b = b + x; g += y; c &= 0x8000; *d = r | g | b | c;
            } else *d = 0;
            d++;
        }
    }
}
