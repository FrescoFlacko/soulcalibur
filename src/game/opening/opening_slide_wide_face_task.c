/* @unit 8c0df1a0-8c0df360 -round=zero -speed */
/* Opening: a wide picture of a face that slides in; also moves one falling leaf. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

#define BACKDROP_DEPTH 0.001f /* behind everything else */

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
    Quad *picture = &quad;
    SceneState *scene = &g_opening_state;
    Task *task = g_task_current;
    SlideWork *w = (SlideWork *)g_task_current_work;
    float one = 1.0f;

    picture->x = w->x;
    picture->y = w->y;
    picture->z = BACKDROP_DEPTH;
    picture->w = 600.0f;
    picture->h = 135.0f;
    picture->u = 128;
    picture->v = 256;
    picture->tex = scene->tex[w->id];
    picture->palette = 16;
    picture->brightness = one;
    picture->alpha = -1;
    picture->rotation = 3;
    render_draw_palette_sprite(picture);
    if ((unsigned int)task->frames < 14) {
        w->x += w->dx;
        w->y += w->dy;
    }
    task->frames++;
}

void opening_animate_leaf_task(void)
{
    FaceTask *face_task = (FaceTask *)g_task_current;
    FaceWork *w = (FaceWork *)g_task_current_work;

    face_task->y -= 0.0005f;
    w->rot_x += 0.001f;
    w->rot_y += 0.1f;
    w->rot_z += 0.001f;
    w->phase += rand_lfsr_unit() * 0.5f;
    w->phase -= math_floor(w->phase);
    w->color = -1;
    if (face_task->y < 0.0f)
        task_destroy((Task *)face_task, SC_TASK_END);
}
