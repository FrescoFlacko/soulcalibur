/* @unit 8c07cba0-8c07cdc0 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { char unk_00[32]; Vec3 pos; } Task;
typedef struct {
    char unk_00[27]; unsigned char alpha; char unk_1C[20]; Vec4 corner[4]; int unk_70; int frame;
    Vec3 speed; int unk_84, unk_88; float time, step;
} Sheet;
extern Task *g_task_current;
extern Sheet *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void), math_sin_turns(float);
extern void task_destroy(Task *, int);

/* A drifting sheet: its corners move apart a little each frame. */
void sand_wave_update(void)
{
    float speed_y, y;
    long n, i;
    Sheet *s;
    Task *t;
    float dx, dy, dz, time, a, k;
    t = g_task_current;
    s = g_task_current_work;
    time = s->time + s->step;
    n = (int)time;
    if (21 < n) s->step *= 0.98f;
    if (n >= 32) {
last:                                   /* makes SHC pick its registers again for the call */
        task_destroy(t, 0);
        return;
    }
    s->time = time;
    s->frame = n;
    a = math_sin_turns(0.03125f * time) * 48.0f - (t->pos.z + 10.0f) * 8.0f + 159.0f;
    if (a < 12.0f) a = 12.0f;
    else if (a > 255.0f) a = 255.0f;
    s->alpha = (int)a;
    dx = s->speed.x;
    speed_y = s->speed.y;
    y = speed_y;
    dy = y;
    dz = s->speed.z;
    for (i = 0; 4 > i; i++) {
        k = (float)(rand() & 0x7fff) * 3.0518507e-07f + 0.995f;
        s->corner[i].x += k * dx;
        s->corner[i].y += dy * k;
        s->corner[i].z += dz * k;
    }
    dx *= rand_lfsr_unit() * 0.06f + 0.95f;
    s->speed.x = dx;
    dz *= (rand_lfsr_unit() * 0.06f + 0.95f);
    s->speed.z = dz;
}
