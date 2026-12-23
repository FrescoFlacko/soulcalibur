/* @unit 8c0d9420-8c0d9560 -round=zero -speed */
#include "game/opening_scene.h"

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
    register PanelBox *b = &g_opening_gradient_box;
    unsigned int *c = g_opening_gradient_colors;

    b->x = w->x;
    b->y = w->y;
    b->z = 0.01f;
    b->w = 640.0f;
    b->h = 900.0f;
    g_opening_gradient_colors[0] = 0xFFD31C07;
    g_opening_gradient_colors[1] = 0xFFD31C07;
    g_opening_gradient_colors[2] = 0xFF050101;
    g_opening_gradient_colors[3] = 0xFF050101;
    render_gradient_box(b, g_opening_gradient_colors, 0, 0);
    w->y -= w->dy;
}

void opening_scroll_blue_gradient_task(void)
{
    register PanelWork *w = (PanelWork *)g_task_current_work;
    register PanelBox *b = &g_opening_gradient_box;
    unsigned int *c = g_opening_gradient_colors;

    b->x = w->x;
    b->y = w->y;
    b->z = 0.01f;
    b->w = 640.0f;
    b->h = 900.0f;
    g_opening_gradient_colors[0] = 0xFF071CD3;
    g_opening_gradient_colors[1] = 0xFF071CD3;
    g_opening_gradient_colors[2] = 0xFF010105;
    g_opening_gradient_colors[3] = 0xFF010105;
    render_gradient_box(b, g_opening_gradient_colors, 0, 0);
    w->y -= w->dy;
}

void opening_draw_red_gradient(void)
{
    register PanelBox *b = &g_opening_gradient_box;
    unsigned int *c = g_opening_gradient_colors;

    b->x = 0.0f;
    b->y = 0.0f;
    b->z = 0.01f;
    b->w = 640.0f;
    b->h = 800.0f;
    g_opening_gradient_colors[0] = 0xFFED1010;
    g_opening_gradient_colors[1] = 0xFFED1010;
    g_opening_gradient_colors[2] = 0xFF050101;
    g_opening_gradient_colors[3] = 0xFF050101;
    render_gradient_box(b, g_opening_gradient_colors, 0, 0);
}
