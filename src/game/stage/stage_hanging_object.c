/* @unit 8c071588-8c0717e0 -round=zero -speed */
#include "game/stage_object.h"

/* Sways a branch; the leaves on it hang from its matrix. */
void stage_hanging_object_update(void)
{
    LeafTask *t = g_task_current;
    Leaf *l = g_task_current_work;
    Matrix m;                   /* neither is used */
    Vec4 v;
    l->phase += rand_lfsr_unit() * 0.002f + 0.0003f;
    l->speed.y += rand_lfsr_unit() * 0.004f + 0.001f;
    l->speed.x += rand_lfsr_unit() * 0.0009f + 0.0003f;
    l->speed.z += rand_lfsr_unit() * 0.0018f + 0.0009f;
    l->m.t.y = t->pos.y + math_sin_turns(l->phase) * 0.1f - 0.05f;
    if (!l->parent) {
        Leaf **slot = (Leaf **)(t->owner + 64);
        *slot = l;
        l->rot.x = l->rot0.x + math_sin_turns(l->speed.x) * 0.004f;
        l->rot.y = l->rot0.y + math_sin_turns(l->speed.y) * 0.015f;
        l->rot.z = l->rot0.z + math_sin_turns(l->speed.z) * 0.007f;
        math_mtx_rot_zyx_inverse(&l->m, l->rot.x, l->rot.y, l->rot.z);
    } else {
        l->m.t.x = t->pos.x;
        l->m.t.y = t->pos.y;
        l->m.t.z = t->pos.z;
        math_mtx_rot_zyx_inverse(&l->m, l->rot.x + math_sin_turns(l->speed.x) * 0.014f,
                     l->rot.y + math_sin_turns(l->speed.y) * 0.119f, l->rot.z + math_sin_turns(l->speed.z) * 0.017f);
        math_mtx_mul(&l->m, l->parent, &l->m);
    }
}

/* The first call: remembers the angles. */
void stage_hanging_object_init(void)
{
    LeafTask *t = g_task_current;
    Leaf *l = g_task_current_work;
    l->rot0.x = l->rot.x;
    l->rot0.y = l->rot.y;
    l->rot0.z = l->rot.z;
    t->update = stage_hanging_object_update;
    stage_hanging_object_update();
}
