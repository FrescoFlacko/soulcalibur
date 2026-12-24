/* @unit 8c05ea20-8c05ec20 @fill NOP:00 -round=zero -speed */
/* The font test screen of the debug menu. */
#include "game/sh4_math.h"

extern char k_fmt_font_test_column_header[], k_fmt_font_test_row_header[], k_fmt_font_test_char[],
    k_fmt_font_test_kana_sample[], k_fmt_font_test_port_a[], k_fmt_font_test_floats[];
extern unsigned short g_system_tick;
extern void text_printf(char *, ...), debug_text_print_stub(char *, ...);
extern float math_atan2_turns(float, float);

/* Shows the whole character set, the date and the angles of the stick. */
void debug_font_test_update(void)
{
    int i, j;
    float x, y;
    int v;
    text_printf(k_fmt_font_test_column_header);
    for (i = 0; i < 16; i++)
        text_printf(k_fmt_font_test_row_header, i + 3, i);
    for (j = 0; j < 16; j++) {
        for (i = 0; i < 16; i++) {
            if (i != 15 || j != 15)
                text_printf(k_fmt_font_test_char, i * 2 + 2, j + 3, i * 16 + j);
        }
    }
    text_printf(k_fmt_font_test_kana_sample);
    debug_text_print_stub(k_fmt_font_test_port_a, 0xbd, 0xd3);
    v = g_system_tick;
    x = (float)(v & 0xff) - 127.5f;
    if (x == 0.0f)
        x = 0.0001f;
    y = (float)(v >> 8 & 0xff) - 127.5f;
    debug_text_print_stub(k_fmt_font_test_floats, math_atan2_turns(y, x), math_atan2_turns(y, x));
}
