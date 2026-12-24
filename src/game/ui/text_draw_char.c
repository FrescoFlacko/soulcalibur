/* @unit 8c068480-8c068680 @fill NOP:00 -round=zero -speed */
/* Draws single characters of a text. */
#include "game/sh4_math.h"
#include "game/sc_ui_defs.h"

typedef struct {
    char unk_00;
    unsigned char mode, list, flags;
    int unk_04;
    unsigned color;
    float x, y, z;
} Font;
extern Font g_text_state;
extern char k_fmt_char_outlined[], k_fmt_char_plain[];
extern void text_printf(char *, ...);

/* Prints one character, or the picture of a button; returns where the next one goes. */
float text_draw_char(char letter, float x, float y, float z, float scale_x, float scale_y,
                     unsigned color, unsigned back)
{
    float height;
    float width = 20.0f;
    int zero = 0;
    char text[2];
    int mode = 0;
    height = 12.0f;
    if (fabsf(x) > 9999.9f)
        x = g_text_state.x;
    if (fabsf(y) > 9999.9f)
        y = g_text_state.y;
    if (scale_x != 1.0f) {
        width *= scale_x;
        mode = 1;
    }
    if (scale_y != 1.0f) {
        height *= scale_y;
        mode = 1;
    }
    if (mode || color >> 24 != 255) {
        if (mode)
            g_text_state.flags |= 1;
        g_text_state.list = 2;
    } else {
        g_text_state.list = 4;
    }
    y -= height;
    g_text_state.x = x;
    g_text_state.y = y;
    g_text_state.z = z;
    if (color & 0xffffff)
        g_text_state.mode = zero;
    else
        g_text_state.mode = 14;
    text[0] = letter;
    text[1] = 0;
    if ((letter >= 'a' && letter <= 'k') || (letter >= 'x' && letter <= 'z')) {
        text_printf(k_fmt_char_outlined, scale_x, scale_y, back, x, y, z * 1.05f, color, text);
    } else {
        text_printf(k_fmt_char_plain, scale_x, scale_y, color, text);
    }
    g_text_state.color = SC_COLOR_WHITE;
    return x + width;
}

/* The same in the colours of the buttons. */
float text_draw_button_char(char letter, float x, float y, float z, int plain, float scale)
{
    unsigned color, back;
    if (!plain) {
        color = 0x77000000;
        if (letter == 'a')
            back = 0xffc04040;
        else if (letter == 'b')
            back = 0xff2870d0;
        else if (letter == 'x')
            back = 0xffc0c030;
        else if (letter == 'y')
            back = 0xff40c058;
        else {
            color = SC_COLOR_WHITE;
            back = 0xff00d030;
        }
    } else {
        color = SC_COLOR_WHITE;
        back = 0xff00d030;
    }
    return text_draw_char(letter, x, y, z, scale, scale, color, back);
}
