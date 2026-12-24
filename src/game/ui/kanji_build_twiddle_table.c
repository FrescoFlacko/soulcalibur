/* @unit 8c08dea0-8c08df60 -round=zero -speed */
/* Order of the texels in a twiddled texture, for the Japanese font. */
#include "game/sc_ui_defs.h"

extern int g_render_scratch, g_kanji_font_buffer;
extern short g_kanji_twiddle_table[];

/* Gather the even bits of a twiddled texture index. */
int kanji_untwiddle_even_bits(unsigned int index)
{
    int bit, value = 0;

    for (bit = 1; bit < 128; bit <<= 1) {
        value |= bit & index;
        index >>= 1;
    }
    return value;
}

void kanji_build_twiddle_table(void)
{
    short *out;
    int i, bit, index;
    int x;
    int y;
    int row;

    g_kanji_font_buffer = g_render_scratch;
    out = g_kanji_twiddle_table;
    for (i = 0; i < 0x4000; i += 4) {
        x = 0;
        y = 0;
        for (index = i, bit = 1; bit < 128; bit <<= 1) {
            y |= index & bit;
            index >>= 1;
            x |= bit & index;
        }
        row = y / 24;
        y = y % 24;
        x += row << 7;
        y *= SC_SCREEN_WIDTH;
        y += x;
        *out++ = y;
    }
}
