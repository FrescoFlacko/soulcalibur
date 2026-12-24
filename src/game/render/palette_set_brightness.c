/* @unit 8c0628e0-8c062e20 @fill NOP -round=zero -speed */
/* Shifts or brightens a range of palette colours. */

#define PALETTE_SIZE 1024 /* colours; the second copy holds the originals */
#define RGB5_BITS 248 /* a five-bit colour moved to the top of a byte */
#define RGB5_ROUND 7.0f
#define COLOR_MAX 252.0f
#define LEVEL_FULL 256
#define LEVEL_MAX 512
#define OPAQUE_BIT 0x8000

extern unsigned g_palette_active[2][1024];

/* Moves palette entries away from (or towards) a colour, which is a palette entry when below 128.
   What overflows in one channel is shared with the other two. */
void palette_shift_from_color(unsigned start, int count, unsigned color, float level)
{
    register unsigned *to, *from;
    float base_r, base_g, base_b;
    unsigned packed;
    if (start >= PALETTE_SIZE)
        return;
    if (count <= 0)
        return;
    if (0)
        packed = count; /* SHC regalloc barrier */
    to = g_palette_active[0] + start;
    from = to + PALETTE_SIZE;
    if (color < 128) {
        packed = from[color];
        base_r = packed >> 7 & RGB5_BITS;
        if (base_r > 0.0f)
            base_r += RGB5_ROUND;
        base_g = packed >> 2 & RGB5_BITS;
        if (base_g > 0.0f)
            base_g += RGB5_ROUND;
        base_b = packed << 3 & RGB5_BITS;
        if (base_b > 0.0f)
            base_b += RGB5_ROUND;
    } else {
        base_r = color >> 16 & 255;
        base_g = color >> 8 & 255;
        base_b = color & 255;
    }
    for (; count > 0; count--) {
        float red, green, blue, spill_b, spill_g, spill_r;
        unsigned x, y, z, packed;
        packed = *from++;
        red = packed >> 7 & RGB5_BITS;
        if (red > 0.0f)
            red += RGB5_ROUND;
        green = packed >> 2 & RGB5_BITS;
        if (green > 0.0f)
            green += RGB5_ROUND;
        blue = packed << 3 & RGB5_BITS;
        if (blue > 0.0f)
            blue += RGB5_ROUND;
        packed &= OPAQUE_BIT;
        /* Move the colour away from the base; what a part cannot hold goes into the other two. */
        spill_r = spill_g = spill_b = 0.0f;
        red += (red - base_r) * level;
        green += (green - base_g) * level;
        blue += (blue - base_b) * level;
        if (red < 0.0f) {
            float excess = red;
            float *spill_first = &spill_g, *spill_second = &spill_b;
            *spill_first += excess;
            *spill_second += excess;
        } else if (red > COLOR_MAX) {
            float excess = red;
            float *spill_first, *spill_second;
            excess -= COLOR_MAX;
            spill_first = &spill_g;
            spill_second = &spill_b;
            *spill_first += excess;
            *spill_second += excess;
        }
        if (green < 0.0f) {
            float excess = green;
            float *spill_first = &spill_r, *spill_second = &spill_b;
            *spill_first += excess;
            *spill_second += excess;
        } else if (green > COLOR_MAX) {
            float excess = green;
            float *spill_first, *spill_second;
            excess -= COLOR_MAX;
            spill_first = &spill_r;
            spill_second = &spill_b;
            *spill_first += excess;
            *spill_second += excess;
        }
        if (blue < 0.0f) {
            float excess = blue;
            float *spill_first = &spill_g, *spill_second = &spill_r;
            *spill_first += excess;
            *spill_second += excess;
        } else if (blue > COLOR_MAX) {
            float excess = blue;
            float *spill_first, *spill_second;
            excess -= COLOR_MAX;
            spill_first = &spill_g;
            spill_second = &spill_r;
            *spill_first += excess;
            *spill_second += excess;
        }
        red += spill_r;
        green += spill_g;
        blue += spill_b;
        if (red < 0.0f)
            red = 0.0f;
        else if (red > COLOR_MAX)
            red = COLOR_MAX;
        if (green < 0.0f)
            green = 0.0f;
        else if (green > COLOR_MAX)
            green = COLOR_MAX;
        if (blue < 0.0f)
            blue = 0.0f;
        else if (blue > COLOR_MAX)
            blue = COLOR_MAX;
        x = red * 0.125f + 0.49f;
        y = green * 0.125f + 0.49f;
        z = blue * 0.125f + 0.49f;
        *to++ = x << 10 | y << 5 | z | packed;
    }
}

/* Darkens palette entries for levels up to 256 and lightens them above that. */
void palette_set_brightness(unsigned start, int count, unsigned level)
{
    register unsigned *from, *to;
    if (start >= PALETTE_SIZE)
        return;
    if (count <= 0)
        return;
    if (level > LEVEL_MAX)
        return;
    to = g_palette_active[0] + start;
    from = to + PALETTE_SIZE;
    if (level <= LEVEL_FULL) {
        for (; count != 0; count--) {
            register unsigned red, green, blue, color;
            color = *from++;
            if (color != 0) {
                red = color & 0x7c00;
                green = color & 0x3e0;
                blue = color & 31;
                color &= OPAQUE_BIT;
                red *= level;
                green *= level;
                red >>= 8;
                red &= 0x7c00;
                green >>= 8;
                blue *= level;
                green &= 0x3e0;
                blue >>= 8;
                blue &= 31;
                *to = red | green | blue | color;
            } else
                *to = 0;
            to++;
        }
    } else {
        level -= 256;
        for (; count != 0; count--) {
            register unsigned red, green, blue, color, x, y;
            if ((color = *from++) != 0) {
                red = color & 0x7c00;
                blue = color;
                blue = blue & 31;
                green = color & 0x3e0;
                x = 0x7c00 - red;
                x *= level;
                x >>= 8;
                x &= 0x7c00;
                y = (0x3e0 - green) * level;
                y >>= 8;
                red += x;
                y &= 0x3e0;
                x = (31 - blue) * level;
                x = x >> 8 & 31;
                blue = blue + x;
                green += y;
                color &= OPAQUE_BIT;
                *to = red | green | blue | color;
            } else
                *to = 0;
            to++;
        }
    }
}
