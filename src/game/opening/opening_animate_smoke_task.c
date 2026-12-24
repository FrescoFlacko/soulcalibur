/* @unit 8c0da500-8c0da5a0 -round=zero -speed */
/* Opening: moves one puff of smoke through its ten pictures. */
#include "game/opening_scene.h"
#include "game/sc_ui_defs.h"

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
    SmokeTask *smoke_task = (SmokeTask *)g_task_current;
    SmokeWork *w = (SmokeWork *)g_task_current_work;
    float time = w->frame_time;
    int frame;

    time += w->frame_step;
    frame = (int)time;
    frame %= 10;
    if (time >= 10.0f) {
        task_destroy((Task *)smoke_task, SC_TASK_END);
        return;
    }
    smoke_task->x += w->dx;
    smoke_task->y += w->dy;
    w->frame_time = time;
    w->turn = time >= 10.0f;
    w->frame = frame;
}
