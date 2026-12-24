/* @unit 8c0df0c0-8c0df1a0 -round=zero -speed */
/* Opening: a tall picture of a face that slides in for 18 frames. */
#include "game/opening_scene.h"

#define BACKDROP_DEPTH 0.001f /* behind everything else */

typedef struct {
    int id;
    float x, y;
    float dx, dy;
} SlideWork;

void opening_slide_tall_face_task(void)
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
    picture->w = 180.0f;
    picture->h = 400.0f;
    picture->u = 128;
    picture->v = 256;
    picture->tex = scene->tex[w->id];
    picture->palette = 16;
    picture->brightness = one;
    picture->alpha = -1;
    picture->rotation = 0;
    render_draw_palette_sprite(picture);
    if ((unsigned int)task->frames < 18) {
        w->x += w->dx;
        w->y += w->dy;
    }
    task->frames++;
}
