/* @unit 8c06b1c0-8c06b380 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { char unk_00[32]; Vec3 pos; char unk_2C[12]; int state; } Task;
typedef struct {
    int unk_00, unk_04; float m[16]; int unk_48, unk_4C, unk_50;
    Vec3 rot, rot0; int unk_6C; Vec3 pos0; int unk_7C;
    float p0, p1, p2, p3;
} Sway;
extern Task *g_task_current;
extern Sway *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void), rand_lcg_unit(void), math_floor(float), math_sin_turns(float);
extern void math_mtx_rot_zyx(float *, float, float, float);

/* Bobs and rolls the object on two pairs of waves. */
void stage_object_float_roll(void)
{
    Task *t = g_task_current;
    Sway *s = g_task_current_work;
    float a, b;
    if (!t->state) {
        s->rot0.x = s->rot.x;
        s->rot0.y = s->rot.y;
        s->rot0.z = s->rot.z;
        s->pos0.x = t->pos.x;
        s->pos0.y = t->pos.y;
        s->pos0.z = t->pos.z;
        s->p0 = rand_lfsr_unit();
        s->p1 = (float)(rand() & 0x7fff) * 3.051851e-05f;
        s->p2 = (float)(rand() & 0x7fff) * 3.051851e-05f;
        s->p3 = rand_lfsr_unit();
        t->state++;
    }
    a = s->p0;
    a -= rand_lcg_unit() * 0.00511f;
    a -= math_floor(a);
    s->p0 = a;
    b = s->p1;
    b += rand_lcg_unit() * 0.002236068f;
    b -= math_floor(b);
    s->p1 = b;
    s->rot.x = s->rot0.x + (math_sin_turns(a) + math_sin_turns(b)) * 0.00277777761221f;
    a = s->p2;
    a += rand_lcg_unit() * 0.007890123f;
    a -= math_floor(a);
    s->p2 = a;
    b = s->p3;
    b -= rand_lcg_unit() * 0.00141421344597f;
    b -= math_floor(b);
    s->p3 = b;
    t->pos.y = s->pos0.y + (math_sin_turns(a) + math_sin_turns(b)) * 0.18f;
    math_mtx_rot_zyx(s->m, s->rot.x, s->rot.y, s->rot.z);
    s->m[13] = t->pos.y;
}
