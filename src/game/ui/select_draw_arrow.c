/* @unit 8c0e5a60-8c0e5de0 -round=zero -speed */
/* Character select: an arrow, and the gauge of the handicap. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

#define GAUGE_OFF 0 /* gauge->mode */
#define GAUGE_BLINKS 1
#define GAUGE_LIT 2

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

void select_draw_arrow(Vec4 *place, unsigned int color, int right, float width, float half_height)
{
    Vec4 v[3];
    unsigned int colors[3];
    Color dim_color;

    dim_color.w = color;
    dim_color.b[3] /= 10;
    colors[2] = color;
    colors[0] = colors[1] = 0;
    v[0].z = v[1].z = v[2].z = place->z;
    v[0].x = v[1].x = place->x;
    if (right)
        v[2].x = place->x + width;
    else
        v[2].x = place->x - width;
    v[0].y = place->y - half_height;
    v[1].y = place->y + half_height;
    v[2].y = place->y;
    render_fill_polygon(3, v, colors, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
}

void select_draw_handicap_gauge(Gauge *gauge, int side)
{
    Box box;
    GaugeColors colors;
    float margin;
    float w;
    unsigned int *side_colors;

    colors = g_select_handicap_gauge_colors;
    box.x = gauge->x - gauge->w / 2.0f;
    box.y = gauge->y - gauge->h / 2.0f;
    box.z = gauge->z;
    box.w = gauge->w;
    box.h = gauge->h;
    switch (gauge->mode) {
    case GAUGE_OFF:
        render_fill_box(&box, 0xD0000000, SC_LIST_TRANSLUCENT);
        break;
    case GAUGE_BLINKS:
        if (g_select_frame_count % 20 < 10)
            render_fill_box(&box, 0xD0000000, SC_LIST_TRANSLUCENT);
        else
            render_fill_box(&box, 0xD0A0A000, SC_LIST_TRANSLUCENT);
        break;
    case GAUGE_LIT:
        render_fill_box(&box, 0xD0A0A000, SC_LIST_TRANSLUCENT);
        break;
    }
    box.x += 3.0f;
    box.y += 3.0f;
    box.w -= 6.0f;
    box.h -= 6.0f;
    box.z += 1.0f;
    render_fill_box(&box, 0xD0A00000, SC_LIST_TRANSLUCENT);
    box.z += 1.0f;
    w = box.w;
    box.w = box.w / gauge->max * gauge->cur;
    if (side == 0) {
        float empty_width = w - box.w;

        box.x += empty_width;
    }
    box.h /= 2.0f;
    render_gradient_box(&box, side_colors = colors.c, SC_LIST_TRANSLUCENT, 0);
    box.y += box.h;
    render_gradient_box(&box, side_colors + 4, SC_LIST_TRANSLUCENT, 0);
    w = 3.0f;
    text_printf(g_select_small_text_style, 0, 255, gauge->z + 5.0f);
    text_set_position(w + gauge->x - gauge->w / 2.0f, gauge->y - gauge->h / 2.0f + w);
    w = text_measure(g_select_handicap_percent_fmt, gauge->cur);
    margin = 3.0f;
    if (side == 0)
        text_set_position(gauge->x + gauge->w / 2.0f - w - margin,
                          gauge->y - gauge->h / 2.0f + margin);
    else
        text_set_position(gauge->x - gauge->w / 2.0f + margin, gauge->y - gauge->h / 2.0f + margin);
    text_printf(g_select_handicap_percent_fmt, gauge->cur);
}
