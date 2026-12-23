/* @unit 8c068480-8c068680 @fill NOP:00 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct {
    char unk_00; unsigned char mode, list, flags;
    int unk_04; unsigned color; float x, y, z;
} Font;
extern Font g_text_state;
extern char k_fmt_char_outlined[], k_fmt_char_plain[];
extern void text_printf(char *, ...);

/* Prints one character, or the picture of a button; returns where the next one goes. */
float text_draw_char(char ch, float x, float y, float z, float sx, float sy, unsigned color, unsigned back)
{
    float h;
    float w = 20.0f;
    int zero = 0;
    char text[2];
    int mode = 0;
    h = 12.0f;
    if (fabsf(x) > 9999.9f) x = g_text_state.x;
    if (fabsf(y) > 9999.9f) y = g_text_state.y;
    if (sx != 1.0f) {
        w *= sx;
        mode = 1;
    }
    if (sy != 1.0f) {
        h *= sy;
        mode = 1;
    }
    if (mode || color >> 24 != 255) {
        if (mode) g_text_state.flags |= 1;
        g_text_state.list = 2;
    } else {
        g_text_state.list = 4;
    }
    y -= h;
    g_text_state.x = x;
    g_text_state.y = y;
    g_text_state.z = z;
    if (color & 0xffffff) g_text_state.mode = zero;
    else g_text_state.mode = 14;
    text[0] = ch;
    text[1] = 0;
    if ((ch >= 'a' && ch <= 'k') || (ch >= 'x' && ch <= 'z')) {
        text_printf(k_fmt_char_outlined, sx, sy, back, x, y, z * 1.05f, color, text);
    } else {
        text_printf(k_fmt_char_plain, sx, sy, color, text);
    }
    g_text_state.color = 0xffe8e8e8;
    return x + w;
}

/* The same in the colours of the buttons. */
float text_draw_button_char(char ch, float x, float y, float z, int plain, float scale)
{
    unsigned color, back;
    if (!plain) {
        color = 0x77000000;
        if (ch == 'a') back = 0xffc04040;
        else if (ch == 'b') back = 0xff2870d0;
        else if (ch == 'x') back = 0xffc0c030;
        else if (ch == 'y') back = 0xff40c058;
        else {
            color = 0xffe8e8e8;
            back = 0xff00d030;
        }
    } else {
        color = 0xffe8e8e8;
        back = 0xff00d030;
    }
    return text_draw_char(ch, x, y, z, scale, scale, color, back);
}
