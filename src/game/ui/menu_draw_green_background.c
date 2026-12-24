/* @unit 8c0f2d80-8c0f2e80 -round=zero -speed */
/* The green menu background that slowly changes its shade. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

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

void menu_draw_green_background(void)
{
    unsigned char channel;
    float sine, cosine;
    float size_cosine, size_sine;
    Color colors[4];

    colors[0].w = 0xFF08100C;
    colors[1].w = 0xFF102010;
    colors[2].w = 0xFF104030;
    colors[3].w = 0xFF196D5F;

    _builtin_fsca(50 * g_system_tick, &sine, &cosine);
    size_sine = _builtin_fabsf(sine);
    size_cosine = _builtin_fabsf(cosine);

    channel = 16.0f + size_sine * 9.0f;
    colors[2].c.r = channel;
    channel = 64.0f + size_sine * 45.0f;
    colors[2].c.g = channel;
    channel = 48.0f + size_sine * 47.0f;
    colors[2].c.b = channel;

    channel = 16.0f + size_cosine * 9.0f;
    colors[3].c.r = channel;
    channel = 64.0f + size_cosine * 45.0f;
    colors[3].c.g = channel;
    channel = 48.0f + size_cosine * 47.0f;
    colors[3].c.b = channel;

    render_gradient_box(&g_menu_background_box, (unsigned int *)colors, SC_LIST_OPAQUE, 0);
}
