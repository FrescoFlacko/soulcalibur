/* @unit 8c0f2d80-8c0f2e80 -round=zero -speed */
#include "game/raw_access.h"

typedef union {
    unsigned int w;
    struct {
        unsigned char b, g, r, a;
    } c;
} Color;

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

extern int g_system_tick;
extern Box g_menu_background_box;
extern void render_gradient_box(Box *box, unsigned int *color, int a, int b);

void menu_draw_green_background(void) {
    unsigned char n;
    float s, c;
    float b, a;
    Color col[4];

    col[0].w = 0xFF08100C;
    col[1].w = 0xFF102010;
    col[2].w = 0xFF104030;
    col[3].w = 0xFF196D5F;

    _builtin_fsca(50 * g_system_tick, &s, &c);
    a = _builtin_fabsf(s);
    b = _builtin_fabsf(c);

    n = 16.0f + a * 9.0f;
    col[2].c.r = n;
    n = 64.0f + a * 45.0f;
    col[2].c.g = n;
    n = 48.0f + a * 47.0f;
    col[2].c.b = n;

    n = 16.0f + b * 9.0f;
    col[3].c.r = n;
    n = 64.0f + b * 45.0f;
    col[3].c.g = n;
    n = 48.0f + b * 47.0f;
    col[3].c.b = n;

    render_gradient_box(&g_menu_background_box, (unsigned int *)col, 0, 0);
}
