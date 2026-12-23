/* @unit 8c06ab20-8c06ad20 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { char unk_00[32]; Vec3 pos; } Task;
typedef struct { Vec3 x; float xw; Vec3 y; float yw; Vec3 z; float zw; Vec3 t; float tw; } Matrix;
typedef struct {
    int unk_00, unk_04; Matrix m; int unk_48; void *parent; short unk_50, flip;
    Vec3 rot; Vec3 speed; int unk_6C, unk_70; float phase, pulse;
} Leaf;
extern Task *g_task_current;
extern Leaf *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void), math_sin_turns(float), math_floor(float);
extern void math_mtx_rot_zyx_inverse(Matrix *, float, float, float), math_mtx_mul(Matrix *, void *, Matrix *);

/* A leaf that hangs from its parent and pulses. */
void stage_object_pulse_on_parent(void)
{
    float s;
    Matrix local;       /* neither is used */
    Vec4 v;
    Task *t = g_task_current;
    Leaf *l = g_task_current_work;
    l->phase += rand_lfsr_unit() * 0.02f + 0.003f;
    l->speed.x += rand_lfsr_unit() * 0.003f + 0.001f;
    l->speed.z += rand_lfsr_unit() * 0.006f + 0.003f;
    l->m.t.y = t->pos.y + math_sin_turns(l->phase) * 0.15f - 0.085f;
    l->flip = 1;
    l->m.t.x = t->pos.x;
    l->m.t.y = t->pos.y;
    l->m.t.z = t->pos.z;
    math_mtx_rot_zyx_inverse(&l->m, l->rot.x, l->rot.y, l->rot.z);
    l->pulse += rand_lfsr_unit() * 0.256f + 0.013f;
    s = (math_sin_turns(l->pulse) + 1.0f) * 0.6f;
    l->m.z.x *= s;
    l->m.z.y *= s;
    l->m.z.z *= s;
    s = 1.0f + math_sin_turns((float)(rand() & 0x7fff) * 3.051851e-05f) * 0.01f;
    l->m.x.x *= s;
    l->m.x.y *= s;
    l->m.x.z *= s;
    math_mtx_mul(&l->m, l->parent, &l->m);
    l->phase -= math_floor(l->phase);
    l->pulse -= math_floor(l->pulse);
    l->speed.x -= math_floor(l->speed.x);
    l->speed.z -= math_floor(l->speed.z);
}
