/* @unit 8c0dbb20-8c0dbba0 -round=zero -speed */
/* Opening: steps the 33 pictures of a flame, upright and mirrored in turn. */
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
    float time = w->frame_time;
    int frame;

    time += w->frame_step;
    frame = (int)time;
    frame %= 33;
    if (time >= 66.0f)
        time -= 66.0f;
    w->frame_time = time;
    w->turn = time >= 33.0f;
    w->frame = frame;
}
