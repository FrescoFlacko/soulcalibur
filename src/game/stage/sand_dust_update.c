/* @unit 8c07ca60-8c07cba0 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { char unk_00[32]; Vec3 pos; } Task;
typedef struct {
    char unk_00[58]; unsigned short frame; char unk_3C[24];
    unsigned char b, g, r, a;
    char unk_58[12]; Vec3 speed; int unk_70; float fade, time, step, cr, cg, cb;
} Puff;
extern Task *g_task_current;
extern Puff *g_task_current_work;
extern float math_sin_turns(float);
extern void task_destroy(Task *, int);

void sand_dust_update(void)
{
    Task *t = g_task_current;
    Puff *p = g_task_current_work;
    float time, v;
    time = p->time;
    time += p->step;
    p->frame = (int)time;
    p->time = time;
    if (p->frame >= 24) {
kill:
        task_destroy(t, 0);
        return;
    }
    v = math_sin_turns(time * 0.0208333320916f);
    if (v > 1.0f) v = 1.0f;
    v *= p->fade;
    if (time > 12.0f && v < 0.032f) goto kill;
    p->a = (int)(240.0f - (t->pos.z + 10.0f) * 10.0f);
    p->r = (int)(p->cr * v);
    p->g = (int)(p->cg * v);
    p->b = (int)(p->cb * v);
    t->pos.x += p->speed.x;
    t->pos.y += p->speed.y;
    t->pos.z += p->speed.z;
}
