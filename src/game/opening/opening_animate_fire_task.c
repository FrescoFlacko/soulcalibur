/* @unit 8c0dbb20-8c0dbba0 -round=zero -speed */
#include "game/opening_scene.h"

typedef struct {
    char pad_00[0x37];
    char turn;
    char wide[2];
    short frame;
    char head[0x78 - 0x3C];
    float frame_step;
    char pad_7C[0x90 - 0x7C];
    float frame_time;
} FireWork;

void opening_animate_fire_task(void)
{
    FireWork *w = (FireWork *)g_task_current_work;
    float f = w->frame_time;
    int n;

    f += w->frame_step;
    n = (int)f;
    n %= 33;
    if (f >= 66.0f)
        f -= 66.0f;
    w->frame_time = f;
    w->turn = f >= 33.0f;
    w->frame = n;
}
