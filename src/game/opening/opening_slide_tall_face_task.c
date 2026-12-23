/* @unit 8c0df0c0-8c0df1a0 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct {
    int id;
    float x, y;
    float dx, dy;
} SlideWork;

void opening_slide_tall_face_task(void)
{
    Quad quad;
    Quad *q = &quad;
    SceneState *s = &g_opening_state;
    Task *t = g_task_current;
    SlideWork *w = (SlideWork *)g_task_current_work;
    float one = 1.0f;

    q->x = w->x;
    q->y = w->y;
    q->z = 0.001f;
    q->w = 180.0f;
    q->h = 400.0f;
    q->u = 128;
    q->v = 256;
    q->tex = s->tex[w->id];
    q->palette = 16;
    q->brightness = one;
    q->alpha = -1;
    q->rotation = 0;
    render_draw_palette_sprite(q);
    if ((unsigned int)t->frames < 18) {
        w->x += w->dx;
        w->y += w->dy;
    }
    t->frames++;
}
