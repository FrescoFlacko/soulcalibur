/* @unit 8c062e20-8c062ec0 @fill NOP -round=zero -speed */
/* Negative colours. */
extern unsigned g_palette_active[][1024];

/* Inverts the colours of palette entries, keeping the transparency bit. */
void palette_invert(int start, int count, int bank)
{
    unsigned color, red, green, blue;
    register unsigned *to, *from;

    if (start >= 1024 || count <= 0)
        return;
    to = g_palette_active[0] + start;
    from = to + (bank != 0) * 1024;
    while (count-- > 0) {
        color = *from++;
        blue = color >> 10;
        green = color >> 5;
        blue &= 31;
        green &= 31;
        blue = 31 - blue;
        red = color & 31;
        green = 31 - green;
        red = 31 - red;
        *to++ = (blue << 10 | green << 5) | color & 0x8000 | red;
    }
}
