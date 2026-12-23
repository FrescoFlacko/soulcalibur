/* @unit 8c062820-8c0628e0 -round=zero -speed */

extern unsigned g_palette_active[], g_palette_dirty_banks;

/* Copies colors into the palette from entry start and marks the banks of 32 it changed. */
void palette_copy_to_active(unsigned *src, unsigned start, unsigned count)
{
    unsigned bank;
    register unsigned i;
    unsigned *d;
    register unsigned *s;
    unsigned n;
    unsigned bit;

    s = src;
    if (start > 0x3ff) return;
    d = g_palette_active + start;
    for (n = count, i = start; n != 0 && i <= 0x400; i++) {
        n--;
        *d++ = *s++;
    }
    n = count - n;
    i = start;
    i = i + n;
    bank = start;
    i = i + 31;
    bank >>= 5;
    i = i >> 5;
    i = i - bank;
    bit = 1 << bank;
    for (; i > 0; i--, bit = bit << 1)
        g_palette_dirty_banks |= bit;
}

/* Copies count colors from entry start to the second palette. */
void palette_store_as_base(unsigned start, int count)
{
    unsigned *s, *d;

    if (start >= 0x400) return;
    if (count <= 0) return;
    s = g_palette_active + start;
    d = s + 0x400;
    while (count-- > 0) *d++ = *s++;
}
