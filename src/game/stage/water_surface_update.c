/* @unit 8c079400-8c079680 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { char unk_00[28]; unsigned address; char unk_20[32]; } Texture;
typedef struct {
    int unk_00, unk_04, tsp; unsigned texture; float u, v; int unk_18;
    float m[12]; float x, y, z;
} Sheet;
typedef struct {
    Texture *frames; Sheet *sheet; int count; float du, dv, time, step; int unk_1C;
    float base_y, unk_24, size, phase, rate, range;
    Vec3 rot; int kind, tsp, unk_4C; float wave;
} Film;
extern Film *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void), math_floor(float), math_sin_turns(float);
extern void math_mtx_rot_zyx(float *, float, float, float);

/* Plays the frames of a texture on a sheet that turns, scrolls and pulses. */
void water_surface_update(void)
{
    Film *f = g_task_current_work;
    Sheet *s;
    Texture *frame;
    float time, step, c, a, k;
    int n;
    time = f->time;
    step = f->step;
    time += step;
    n = (int)time;
    if (step > 0.0f) {
        if (n >= f->count) {
            n = 0;
            time -= (float)f->count;
        }
    } else if (time < 0.0f) {
        int count = f->count;
        time += (float)count;
        n = count - 1;
    }
    f->time = time;
    s = f->sheet;
    switch (f->kind) {
    case 1:
        if (n & 1) s->u = 0.5f;
        else s->u = 0.0f;
        s->v = 0.0f;
        n >>= 1;
        f->wave += (float)(rand() & 0x7fff) * 3.0518508e-07f + 0.0003f;
        f->wave -= math_floor(f->wave);
        f->rot.y = math_sin_turns(f->wave) * 0.0001f;
        break;
    case 2:
        f->wave -= (float)(rand() & 0x7fff) * 3.0518508e-09f + 0.00005f;
        f->wave -= math_floor(f->wave);
        f->rot.y = f->wave;
    case 0:
        c = s->u;
        c += f->du;
        if (c > 2.0f) c -= 1.0f;
        else if (c < 0.0f) c += 2.0f;
        s->u = c;
        c = s->v;
        c += f->dv;
        if (c > 2.0f) c -= 1.0f;
        else if (c < 0.0f) c += 2.0f;
        s->v = c;
        break;
    }
    frame = &f->frames[n];
    s->texture = (frame->address >> 3 & 0x1fffff) | 0xab000000;
    a = f->phase;
    a += rand_lfsr_unit() * f->rate;
    f->phase = a;
    k = f->range;
    s->y = f->size = f->base_y - k + math_sin_turns(a) * k;
    s->x = 0.0f;
    s->z = 0.0f;
    math_mtx_rot_zyx(s->m, f->rot.x, f->rot.y, f->rot.z);
    s->tsp = f->tsp;
}
