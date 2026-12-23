/* @unit 8c0df1a0-8c0df360 -round=zero -speed */
#include "game/opening_setup.h"

typedef struct {
    float rot_x, rot_y, rot_z;
    char image[0x18 - 0x0C];
    int color;
    char offset_color[0x98 - 0x1C];
    float phase;
} FaceWork;

typedef struct {
    char pad_00[0x24];
    float y;
} FaceTask;

extern float rand_lfsr_unit(void);
extern float math_floor(float x);

typedef struct {
    int id;
    float x, y;
    float dx, dy;
} SlideWork;

void opening_slide_wide_face_task(void)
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
    q->w = 600.0f;
    q->h = 135.0f;
    q->u = 128;
    q->v = 256;
    q->tex = s->tex[w->id];
    q->palette = 16;
    q->brightness = one;
    q->alpha = -1;
    q->rotation = 3;
    render_draw_palette_sprite(q);
    if ((unsigned int)t->frames < 14) {
        w->x += w->dx;
        w->y += w->dy;
    }
    t->frames++;
}

void opening_animate_leaf_task(void)
{
    FaceTask *t = (FaceTask *)g_task_current;
    FaceWork *w = (FaceWork *)g_task_current_work;

    t->y -= 0.0005f;
    w->rot_x += 0.001f;
    w->rot_y += 0.1f;
    w->rot_z += 0.001f;
    w->phase += rand_lfsr_unit() * 0.5f;
    w->phase -= math_floor(w->phase);
    w->color = -1;
    if (t->y < 0.0f)
        task_destroy((Task *)t, 0);
}
