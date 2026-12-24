/* @unit 8c0d9420-8c0d9560 -round=zero -speed */
/* Opening: red and blue gradients that scroll behind a scene. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

typedef struct {
    float x, y;
    float w, h;
    float z;
} PanelBox;

typedef struct {
    int unk_00;
    float x, y;
    int unk_0C;
    float dy;
} PanelWork;

extern unsigned int g_opening_gradient_colors[4];
extern PanelBox g_opening_gradient_box;
extern void render_gradient_box();

void opening_scroll_red_gradient_task(void)
{
    register PanelWork *w = (PanelWork *)g_task_current_work;
    register PanelBox *box = &g_opening_gradient_box;
    unsigned int *colors = g_opening_gradient_colors;

    box->x = w->x;
    box->y = w->y;
    box->z = 0.01f;
    box->w = SC_SCREEN_WIDTH_F;
    box->h = 900.0f;
    g_opening_gradient_colors[0] = 0xFFD31C07;
    g_opening_gradient_colors[1] = 0xFFD31C07;
    g_opening_gradient_colors[2] = 0xFF050101;
    g_opening_gradient_colors[3] = 0xFF050101;
    render_gradient_box(box, g_opening_gradient_colors, SC_LIST_OPAQUE, 0);
    w->y -= w->dy;
}

void opening_scroll_blue_gradient_task(void)
{
    register PanelWork *w = (PanelWork *)g_task_current_work;
    register PanelBox *box = &g_opening_gradient_box;
    unsigned int *colors = g_opening_gradient_colors;

    box->x = w->x;
    box->y = w->y;
    box->z = 0.01f;
    box->w = SC_SCREEN_WIDTH_F;
    box->h = 900.0f;
    g_opening_gradient_colors[0] = 0xFF071CD3;
    g_opening_gradient_colors[1] = 0xFF071CD3;
    g_opening_gradient_colors[2] = 0xFF010105;
    g_opening_gradient_colors[3] = 0xFF010105;
    render_gradient_box(box, g_opening_gradient_colors, SC_LIST_OPAQUE, 0);
    w->y -= w->dy;
}

void opening_draw_red_gradient(void)
{
    register PanelBox *box = &g_opening_gradient_box;
    unsigned int *colors = g_opening_gradient_colors;

    box->x = 0.0f;
    box->y = 0.0f;
    box->z = 0.01f;
    box->w = SC_SCREEN_WIDTH_F;
    box->h = 800.0f;
    g_opening_gradient_colors[0] = 0xFFED1010;
    g_opening_gradient_colors[1] = 0xFFED1010;
    g_opening_gradient_colors[2] = 0xFF050101;
    g_opening_gradient_colors[3] = 0xFF050101;
    render_gradient_box(box, g_opening_gradient_colors, SC_LIST_OPAQUE, 0);
}
