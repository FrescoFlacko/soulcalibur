/* @unit 8c0f1fa0-8c0f2400 -round=zero -speed */
/* A slanted bar, a frame, and the portrait icon of a character. */
#include "game/sc_ui_defs.h"
typedef struct {
    float x, y, z, w;
} Point;

typedef struct {
    float x, y;
    float w, h;
    float z;
    unsigned int *color;
} Panel;

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    float x, y;
    float w, h;
    float u, v;
    float du, dv;
    float z;
    unsigned int *color;
    unsigned int tsp, tcw;
} TaRect;

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char unk_0C[0x1C - 0x0C];
    unsigned int addr;
    char unk_20[0x40 - 0x20];
} TexEntry;

typedef struct {
    unsigned int c[4];
} Colors;

#define TEX_ADDR(t) (((t)->addr >> 3 & 0x1FFFFF) | (t)->format)

typedef struct {
    float x, y, z;
    float w, h;
    float scale;
    float light;
    float alpha;
    int tex;
} Portrait;

typedef union {
    unsigned int argb;
    unsigned char b[4];
} PackedArgb;

typedef struct {
    Colors c[3][2];
} BlankColors;

extern TexEntry g_texture_table[];
extern BlankColors g_menu_blank_icon_colors;
extern void render_gradient_box(Box *box, Colors *colors, int mode, int flags);
extern void render_rect_translucent_textured(TaRect *r);
extern void render_submit_color_strip(Point *p, unsigned int *color, int n, int list,
                                      unsigned int a, unsigned int b, unsigned int c);
extern void render_fill_box(Box *b, unsigned int *color, int n);

void menu_draw_slanted_bar(Box *box, unsigned int *color, float slant)
{
    Point v[4];
    float right = box->x + box->w;
    float bottom = box->y + box->h;

    v[0].z = v[1].z = v[2].z = v[3].z = box->z;
    v[0].x = box->x;
    v[0].y = box->y;
    v[1].x = box->x + slant;
    v[1].y = bottom;
    v[2].x = right;
    v[2].y = box->y;
    v[3].x = right + slant;
    v[3].y = bottom;
    render_submit_color_strip(v, color, 4, 2, SC_PCW_COLOR_STRIP, SC_ISP_DEPTH_GEQUAL,
                              SC_TSP_ALPHA_COLOR);
}

void menu_draw_frame(Panel *panel)
{
    Box box;

    box.x = panel->x;
    box.y = panel->y;
    box.z = panel->z;
    box.w = panel->w + 1.0f;
    box.h = 1.0f;
    render_fill_box(&box, panel->color, SC_LIST_OPAQUE);
    box.y = panel->y + panel->h;
    render_fill_box(&box, panel->color, SC_LIST_OPAQUE);
    box.w = 1.0f;
    box.h = panel->h;
    box.y = panel->y;
    render_fill_box(&box, panel->color, SC_LIST_OPAQUE);
    box.x = panel->x + panel->w;
    render_fill_box(&box, panel->color, SC_LIST_OPAQUE);
}

/* Draws the portrait icon of a character, centred on p->x and p->y, with a two-line frame. A negative texture
 * number draws one of the blank icons, made of two gradient boxes, instead. */
void menu_draw_character_icon(Portrait *portrait)
{
    TaRect rect;
    unsigned int colors[4];
    PackedArgb color;
    Panel frame;
    TexEntry *texture = &g_texture_table[portrait->tex];
    unsigned int i;

    color.b[3] = (int)(portrait->alpha * SC_COLOR_MAX_F);
    color.b[2] = (int)(portrait->light * SC_COLOR_MAX_F);
    color.b[1] = (int)(portrait->light * SC_COLOR_MAX_F);
    color.b[0] = (int)(portrait->light * SC_COLOR_MAX_F);
    for (i = 0; i < 4; i++)
        colors[i] = color.argb;
    /* The picture. */
    rect.x = portrait->x;
    rect.y = portrait->y;
    rect.z = portrait->z;
    rect.w = portrait->w * portrait->scale;
    rect.h = portrait->h * portrait->scale;
    rect.x -= rect.w / 2.0f;
    rect.y -= rect.h / 2.0f;
    rect.u = 0.0f;
    rect.v = 0.0f;
    rect.du = portrait->w / 64.0f;
    rect.dv = portrait->h / 128.0f;
    rect.color = colors;
    rect.tsp = 0x94B020DC;
    rect.tcw = TEX_ADDR(texture);
    if (portrait->tex >= 0) {
        render_rect_translucent_textured(&rect);
    } else {
        Box half;
        BlankColors blank;
        int blank_id;
        unsigned int *gradient;

        blank = g_menu_blank_icon_colors;
        blank_id = -portrait->tex - 1;
        half.x = rect.x;
        half.y = rect.y;
        half.z = rect.z;
        half.w = rect.w;
        half.h = rect.h / 2.0f;
        render_gradient_box(&half, gradient = blank.c[blank_id][0].c, SC_LIST_TRANSLUCENT, 0);
        half.y = rect.y + half.h;
        render_gradient_box(&half, gradient + 4, SC_LIST_TRANSLUCENT, 0);
    }
    /* The frame: a light line outside, a dark one inside it. */
    color.b[3] = 255;
    color.b[2] = (int)(portrait->light * 99.0f);
    color.b[1] = (int)(portrait->light * 115.0f);
    color.b[0] = (int)(portrait->light * 147.0f);
    frame.x = rect.x;
    frame.y = rect.y;
    frame.z = portrait->z + 1.0f;
    frame.w = portrait->w * portrait->scale;
    frame.h = portrait->h * portrait->scale;
    frame.color = (unsigned int *)color.argb;
    menu_draw_frame(&frame);
    frame.x++;
    frame.y++;
    frame.w -= 2.0f;
    frame.h -= 2.0f;
    color.b[3] = 255;
    color.b[2] = (int)(portrait->light * 16.0f);
    color.b[1] = (int)(portrait->light * 16.0f);
    color.b[0] = (int)(portrait->light * 32.0f);
    frame.color = (unsigned int *)color.argb;
    menu_draw_frame(&frame);
}
