/* @unit 8c062e20-8c062ec0 @fill NOP -round=zero -speed */
extern unsigned g_palette_active[][1024];

/* Inverts the colours of palette entries, keeping the transparency bit. */
void palette_invert(int start, int count, int bank)
{
    unsigned c, r, g, b;
    register unsigned *d, *s;

    if (start >= 1024 || count <= 0) return;
    d = g_palette_active[0] + start; s = d + (bank != 0) * 1024;
    while (count-- > 0) {
        c = *s++;
        b = c >> 10; g = c >> 5; b &= 31; g &= 31; b = 31 - b; r = c & 31; g = 31 - g; r = 31 - r;
        *d++ = (b << 10 | g << 5) | c & 0x8000 | r;
    }
}
