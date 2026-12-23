/* @unit 8c0da500-8c0da5a0 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct {
    char pad_00[0x37];
    char turn;
    char pad_38[2];
    short frame;
    char pad_3C[0x70 - 0x3C];
    float frame_time;
    float frame_step;
    char pad_78[4];
    float dx;
    float dy;
} SmokeWork;

typedef struct {
    char pad_00[0x20];
    float x;
    float y;
} SmokeTask;

void opening_animate_smoke_task(void)
{
    SmokeTask *t = (SmokeTask *)g_task_current;
    SmokeWork *w = (SmokeWork *)g_task_current_work;
    float f = w->frame_time;
    int n;

    f += w->frame_step;
    n = (int)f;
    n %= 10;
    if (f >= 10.0f) {
        task_destroy((Task *)t, 0);
        return;
    }
    t->x += w->dx;
    t->y += w->dy;
    w->frame_time = f;
    w->turn = f >= 10.0f;
    w->frame = n;
}
