/* @unit 8c0df540-8c0df620 -round=zero -speed */
#include "game/opening_setup.h"

void opening_leaf_noop_stub(void)
{
}

void opening_slide_leaf_picture_task(void)
{
    SceneState *s;
    Task *t;
    Quad quad;
    Quad *q;
    int f;

    /* debug print, compiled out */
    if (0) debug_print_stub(0, quad);
    t = g_task_current;
    s = &g_opening_state;
    q = &quad;
    f = t->frames;
    q->x = -(f * 46.0f) + 640.0f;
    q->y = f * 42.0f + -1200.0f;
    q->z = 10.001f;
    q->w = 1200.0f;
    q->h = 1200.0f;
    q->u = 256;
    q->v = 256;
    q->tex = (float)s->tex[1];
    q->brightness = 1.0f;
    q->palette = 16;
    q->alpha = -2;
    q->rotation = 0;
    render_draw_palette_sprite(q);
    if (TASK_FRAMES(t) > 40)
        task_destroy(t, 0);
    t->frames++;
}
