/* @unit 8c0e5a60-8c0e5de0 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    float x, y, z;
    float w, h;
    int cur;
    int max;
    int unk_1C;
    int mode;
} Gauge;

typedef union {
    unsigned int w;
    unsigned char b[4];
} Color;

typedef struct {
    unsigned int c[8];
} GaugeColors;

extern GaugeColors g_select_handicap_gauge_colors;
extern unsigned int g_select_frame_count;
extern char g_select_small_text_style[];
extern char g_select_handicap_percent_fmt[];
extern void render_fill_box(Box *b, unsigned int color, int mode);
extern void render_gradient_box(Box *box, unsigned int *color, int a, int b);
extern void render_fill_polygon(int n, Vec4 *v, unsigned int *c, int a, unsigned int b);
extern void text_printf(char *fmt, ...);
extern void text_set_position(float x, float y);
extern float text_measure(char *fmt, ...);

void select_draw_arrow(Vec4 *p, unsigned int color, int right, float w, float h)
{
    Vec4 v[3];
    unsigned int c[3];
    Color d;

    d.w = color;
    d.b[3] /= 10;
    c[2] = color;
    c[0] = c[1] = 0;
    v[0].z = v[1].z = v[2].z = p->z;
    v[0].x = v[1].x = p->x;
    if (right)
        v[2].x = p->x + w;
    else
        v[2].x = p->x - w;
    v[0].y = p->y - h;
    v[1].y = p->y + h;
    v[2].y = p->y;
    render_fill_polygon(3, v, c, 2, 0x84000000);
}

void select_draw_handicap_gauge(Gauge *g, int side)
{
    Box b;
    GaugeColors c;
    float n;
    float w;
    unsigned int *q;

    c = g_select_handicap_gauge_colors;
    b.x = g->x - g->w / 2.0f;
    b.y = g->y - g->h / 2.0f;
    b.z = g->z;
    b.w = g->w;
    b.h = g->h;
    switch (g->mode) {
    case 0:
        render_fill_box(&b, 0xD0000000, 2);
        break;
    case 1:
        if (g_select_frame_count % 20 < 10)
            render_fill_box(&b, 0xD0000000, 2);
        else
            render_fill_box(&b, 0xD0A0A000, 2);
        break;
    case 2:
        render_fill_box(&b, 0xD0A0A000, 2);
        break;
    }
    b.x += 3.0f;
    b.y += 3.0f;
    b.w -= 6.0f;
    b.h -= 6.0f;
    b.z += 1.0f;
    render_fill_box(&b, 0xD0A00000, 2);
    b.z += 1.0f;
    w = b.w;
    b.w = b.w / g->max * g->cur;
    if (side == 0) {
        float d = w - b.w;

        b.x += d;
    }
    b.h /= 2.0f;
    render_gradient_box(&b, q = c.c, 2, 0);
    b.y += b.h;
    render_gradient_box(&b, q + 4, 2, 0);
    w = 3.0f;
    text_printf(g_select_small_text_style, 0, 255, g->z + 5.0f);
    text_set_position(w + g->x - g->w / 2.0f, g->y - g->h / 2.0f + w);
    w = text_measure(g_select_handicap_percent_fmt, g->cur);
    n = 3.0f;
    if (side == 0)
        text_set_position(g->x + g->w / 2.0f - w - n, g->y - g->h / 2.0f + n);
    else
        text_set_position(g->x - g->w / 2.0f + n, g->y - g->h / 2.0f + n);
    text_printf(g_select_handicap_percent_fmt, g->cur);
}
