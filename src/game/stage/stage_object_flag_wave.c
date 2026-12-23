/* @unit 8c06a080-8c06a460 -round=zero -speed */
#include "game/stage_object.h"

/* A flag: gusts swing it, and it stretches and folds as they pass. */
void stage_object_flag_wave(void)
{
    LeafTask *t = g_task_current;
    Leaf *l = g_task_current_work;
    Matrix *m;
    float gust, s, k;
    l->pulse += rand_lfsr_unit() * 0.004f + 0.0005f;
    math_sin_turns(l->pulse);
    l->phase += rand_lfsr_unit() * 0.005f + 0.001f;
    l->speed.y += rand_lfsr_unit() * 0.007f + 0.001f;
    l->speed.x += (float)(rand() & 0x7fff) * 2.6856288e-06f + 0.0013f;
    l->speed.z += rand_lfsr_unit() * 0.078f + 0.0075f;
    l->unk_8C *= rand_lfsr_unit() * 0.01f;
    l->rot0.z += (float)(rand() & 0x7fff) * 3.357036e-07f - 0.0017f;
    gust = (math_cos_turns(l->rot0.z) + 1.0f) * 0.5f;
    l->m.t.y = t->pos.y + math_sin_turns(l->phase) * 0.03f;
    m = &l->m;
    m->t.x = t->pos.x;
    m->t.z = t->pos.z;
    math_mtx_rot_yzx_inverse(m, math_sin_turns(l->speed.x) * (1.0f - gust * 0.7f) * 0.0323f,
                 l->rot.y + math_sin_turns(l->speed.y) * 0.03f,
                 l->rot.z + gust * (math_sin_turns(l->unk_8C) * 0.03f + 0.06f) + 0.015f);
    l->stretch_phase -= rand_lfsr_unit() * 0.001f + 0.0005f;
    s = fabsf(math_sin_turns(l->stretch_phase) * 0.25f) + 0.85f;
    m->z.x *= s;
    m->z.y *= s;
    m->z.z *= s;
    l->scale_phase += rand_lfsr_unit() * 0.075f + 0.033f;
    l->scale_phase -= math_floor(l->scale_phase);
    k = math_sin_turns(l->scale_phase) * (2.0f - s);
    m->x.x *= k;
    m->x.y *= k;
    m->x.z *= k;
    l->rot0.x += rand_lfsr_unit() * 0.0011f + 0.0011f;
    l->rot0.x -= math_floor(l->rot0.x);
    k = 1.0f + math_sin_turns(l->rot0.x) * 0.1f;
    m->y.x *= k;
    m->y.y *= k;
    m->y.z *= k;
    math_mtx_mul(m, l->parent, m);
    l->stretch_phase -= math_floor(l->stretch_phase);
    l->phase -= math_floor(l->phase);
    l->pulse -= math_floor(l->pulse);
    l->rot0.z -= math_floor(l->rot0.z);
    l->unk_8C -= math_floor(l->unk_8C);
    l->speed.x -= math_floor(l->speed.x);
    l->speed.y -= math_floor(l->speed.y);
    l->speed.z -= math_floor(l->speed.z);
}
