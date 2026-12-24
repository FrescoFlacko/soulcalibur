/* @unit 8c062820-8c0628e0 -round=zero -speed */
/* Copies colours into the active palette, or into the one kept as its base. */

extern unsigned g_palette_active[], g_palette_dirty_banks;

/* Copies colors into the palette from entry start and marks the banks of 32 it changed. */
void palette_copy_to_active(unsigned *source, unsigned start, unsigned count)
{
    unsigned bank;
    register unsigned i;
    unsigned *to;
    register unsigned *from;
    unsigned left;
    unsigned bit;

    from = source;
    if (start > 0x3ff)
        return;
    to = g_palette_active + start;
    for (left = count, i = start; left != 0 && i <= 0x400; i++) {
        left--;
        *to++ = *from++;
    }
    left = count - left;
    i = start;
    i = i + left;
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
    unsigned *from, *to;

    if (start >= 0x400)
        return;
    if (count <= 0)
        return;
    from = g_palette_active + start;
    to = from + 0x400;
    while (count-- > 0)
        *to++ = *from++;
}
