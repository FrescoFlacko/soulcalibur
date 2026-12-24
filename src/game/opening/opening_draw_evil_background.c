/* @unit 8c0d9560-8c0d9700 -round=zero -speed */
/* Opening: the plain gradients behind the "evil" scene and Hwang's scene. */
#include "game/sc_ui_defs.h"
typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    unsigned int c[4];
} Colors;

extern Colors g_opening_gradient_colors;
extern Box g_opening_gradient_box;
extern void render_gradient_box(Box *box, Colors *colors, int mode, int flags);

extern void debug_print_stub(char *fmt, ...);
/* float to unsigned int, as the library conversion does it */
#define U(x) (unsigned int)(int)((x) > 2147483648.0f ? (x) + -4294967296.0f : (x))
void opening_draw_evil_background(int time)
{
    Box *box = &g_opening_gradient_box;
    Colors *colors;
    unsigned int color = 0xFF263042;

    if (time > 240) {
        float bright;
        unsigned int red, green, blue;

        bright = 1.0f - (time - 240) * 0.008f;
        if (bright < 0.15f)
            bright = 0.15f;
        red = U(bright * 38.0f);
        green = U(bright * 48.0f);
        blue = U(bright * 66.0f);
        color = (red << 16) + (green << 8) + blue;
    }
    colors = &g_opening_gradient_colors;
    colors->c[0] = color | SC_COLOR_OPAQUE;
    colors->c[1] = color | SC_COLOR_OPAQUE;
    colors->c[2] = color | SC_COLOR_OPAQUE;
    colors->c[3] = color | SC_COLOR_OPAQUE;
    /* debug print, compiled out */
    if (0)
        debug_print_stub(0); /* SHC regalloc barrier */
    box->x = 0.0f;
    box->y = 0.0f;
    box->z = 0.0001f;
    box->w = SC_SCREEN_WIDTH_F;
    box->h = SC_SCREEN_HEIGHT_F;
    render_gradient_box(box, colors, SC_LIST_OPAQUE, 0);
}

void opening_draw_hwang_background(void)
{
    unsigned int color;
    Box *box;
    Colors *colors = &g_opening_gradient_colors;

    /* debug print, compiled out */
    if (0)
        debug_print_stub(0); /* SHC regalloc barrier */
    box = &g_opening_gradient_box;
    color = 0xFF0A0E1B;
    box->x = 0.0f;
    box->y = 0.0f;
    box->z = 0.0001f;
    box->w = SC_SCREEN_WIDTH_F;
    box->h = SC_SCREEN_HEIGHT_F;
    colors->c[0] = color;
    colors->c[1] = color;
    color = 0xFF294024;
    colors->c[2] = color;
    colors->c[3] = color;
    render_gradient_box(box, colors, SC_LIST_OPAQUE, 0);
}
