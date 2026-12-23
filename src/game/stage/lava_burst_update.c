/* @unit 8c074d20-8c074fe0 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    char unk_14[12];
    float x, y, z, w;
    int unk_30, unk_34, unk_38, unk_3C;
    char work[188];
    int index;
} Task;
typedef struct {
    char unk_00[32];
    float u, v, sx, sy;
    char unk_30[10];
    short frame;
    char unk_3C[40];
    float *ground, time, rate, sway;
} Leaf;
typedef struct {
    char unk_00[32];
    float u, v, sx, sy;
    char unk_30[10];
    short frame;
    char unk_3C[8];
    float *ground, time, rate;
} Splash;
extern Task *g_task_current;
extern void *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void), math_sin_turns(float), math_get_last_cos(void), math_hypot_2d(float, float);
extern void task_destroy(Task *, int);

/* A leaf that flutters down a slope; every other one goes the other way. */
void lava_small_bubble_update(void)
{
    register Task *t = g_task_current;
    register Leaf *l = g_task_current_work;
    float a, b, s, c;
    int n, odd;
    t->y = *l->ground - math_hypot_2d(t->x, t->z) * 0.04f + -0.8f;
    a = l->time;
    a += l->rate + rand_lfsr_unit() * 0.05f;
    n = (int)a;
    if (n >= 32) {
        task_destroy(t, 0);
        return;
    }
    l->frame = n;
    l->time = a;
    l->sx = (float)(rand() & 0x7fff) * 1.2207403e-06f + 0.98f;
    l->sy = (float)(rand() & 0x7fff) * 1.2207403e-06f + 0.98f;
    b = l->sway;
    odd = t->index & 1;
    if (odd) b += 0.005f;
    else b -= 0.005f;
    l->sway = b;
    s = math_sin_turns(b);
    c = math_get_last_cos();
    if (odd) t->y -= s * 0.04f;
    else t->y -= c * 0.04f;
    t->x += s * 0.025f;
    t->z += c * 0.025f;
}

/* A splash on the slope, which slows down and spreads towards its end. */
void lava_burst_update(void)
{
    Task *t = g_task_current;
    Splash *p = g_task_current_work;
    float a;
    int n;
    t->y = *p->ground - math_hypot_2d(t->x, t->z) * 0.04f;
    a = p->time;
    a += p->rate + rand_lfsr_unit() * 0.05f;
    if (a > 31.499999f) {
        p->rate *= 0.98f;
        p->u *= 1.005f;
        p->v *= 1.005f;
    }
    n = (int)a;
    if (n >= 45) {
        task_destroy(t, 0);
        return;
    }
    p->frame = n;
    p->time = a;
    p->sx = (float)(rand() & 0x7fff) * 1.2207403e-06f + 0.98f;
    p->sy = (float)(rand() & 0x7fff) * 1.2207403e-06f + 0.98f;
}
