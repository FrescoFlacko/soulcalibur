/* @unit 8c07ca60-8c07cba0 -round=zero -speed */
/* A puff of blown dust. */
#include "game/sh4_math.h"

typedef struct {
    char unk_00[32];
    Vec3 pos;
} Task;
typedef struct {
    char unk_00[58];
    unsigned short frame;
    char unk_3C[24];
    unsigned char b, g, r, a;
    char unk_58[12];
    Vec3 speed;
    int unk_70;
    float fade, time, step, cr, cg, cb;
} Puff;
extern Task *g_task_current;
extern Puff *g_task_current_work;
extern float math_sin_turns(float);
extern void task_destroy(Task *, int);

#define ALPHA_START 240.0f
#define ALPHA_PER_DEPTH 10.0f
#define FRAME_END 24
#define TIME_LIMIT 12.0f

void sand_dust_update(void)
{
    Task *task = g_task_current;
    Puff *p = g_task_current_work;
    float time, v;
    time = p->time;
    time += p->step;
    p->frame = (int)time;
    p->time = time;
    if (p->frame >= FRAME_END) {
    kill:
        task_destroy(task, 0);
        return;
    }
    v = math_sin_turns(time * 0.0208333320916f);
    if (v > 1.0f)
        v = 1.0f;
    v *= p->fade;
    if (time > TIME_LIMIT && v < 0.032f)
        goto kill;
    p->a = (int)(ALPHA_START - (task->pos.z + 10.0f) * ALPHA_PER_DEPTH);
    p->r = (int)(p->cr * v);
    p->g = (int)(p->cg * v);
    p->b = (int)(p->cb * v);
    task->pos.x += p->speed.x;
    task->pos.y += p->speed.y;
    task->pos.z += p->speed.z;
}
