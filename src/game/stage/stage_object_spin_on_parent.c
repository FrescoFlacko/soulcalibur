/* @unit 8c06a900-8c06ab20 -round=zero -speed */
#include "game/stage_object.h"

/* A leaf that turns on all three axes about its parent's origin. */
void stage_object_spin_on_parent(void)
{
    LeafTask *t = g_task_current;
    Leaf *l = g_task_current_work;
    Matrix m;                   /* not used */
    Vec4 v;
    l->phase += rand_lfsr_unit() * 0.02f + 0.003f;
    l->speed.x += rand_lfsr_unit() * 0.003f + 0.001f;
    l->speed.z += rand_lfsr_unit() * 0.006f + 0.003f;
    l->m.t.y = t->pos.y + math_sin_turns(l->phase) * 0.15f - 0.085f;
    l->flip = 1;
    l->pulse += rand_lfsr_unit() * 0.256f + 0.013f;
    l->speed.y += rand_lfsr_unit() * 0.02f + 0.011f;
    ld_ext(l->parent);
    ftrv(&t->pos, &v);
    l->m.t.x = l->m.t.y = l->m.t.z = 0.0f;
    math_mtx_rot_zyx_inverse(&l->m, l->rot.x + math_sin_turns(l->speed.x) * 0.014f,
                 l->rot.y + math_sin_turns(l->speed.y) * 0.031f, l->rot.z + math_sin_turns(l->speed.z) * 0.017f);
    math_mtx_mul(&l->m, l->parent, &l->m);
    l->phase -= math_floor(l->phase);
    l->pulse -= math_floor(l->pulse);
    l->speed.x -= math_floor(l->speed.x);
    l->speed.y -= math_floor(l->speed.y);
    l->speed.z -= math_floor(l->speed.z);
}
