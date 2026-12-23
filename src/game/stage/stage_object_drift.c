/* @unit 8c06a640-8c06a900 -round=zero -speed */
#include "game/stage_object.h"

/* A leaf that drifts about its place, or the mirror image of the one it hangs from. */
void stage_object_drift(void)
{
    LeafTask *t = g_task_current;
    Leaf *l = g_task_current_work;
    Matrix m;                   /* neither is used */
    Vec4 v;
    l->phase += rand_lfsr_unit() * 0.02f + 0.003f;
    l->speed.x += rand_lfsr_unit() * 0.003f + 0.001f;
    l->speed.z += rand_lfsr_unit() * 0.006f + 0.003f;
    l->flip = 1;
    if (!l->parent) {
        l->rot0.y += rand_lfsr_unit() * 0.015f + 0.005f;
        l->rot0.z -= (float)(rand() & 0x7fff) * 4.5777763e-07f + 0.005f;
        l->speed.y += rand_lfsr_unit() * 0.01f + 0.005f;
        l->m.t.x = t->pos.x + math_sin_turns(l->rot0.y) * 0.15f;
        l->m.t.z = t->pos.z + math_sin_turns(l->rot0.z) * 0.25f;
        l->m.t.y = t->pos.y + math_sin_turns(l->phase) * 0.07f - 0.115f;
        math_mtx_rot_zyx_inverse(&l->m, l->rot.x + math_sin_turns(l->speed.x) * 0.0105f,
                     l->rot.y + math_sin_turns(l->speed.y) * 0.007f, l->rot.z + math_sin_turns(l->speed.z) * 0.0103f);
    } else {
        l->m.t.x = l->parent->t.x + 0.4f;
        l->m.t.y = (-l->parent->t.y - 0.94f) * 0.5f - 0.83f;
        l->m.t.z = l->parent->t.z;
        math_mtx_rot_zyx_inverse(&l->m, l->rot.x, l->rot.y, l->rot.z);
    }
    l->phase -= math_floor(l->phase);
    l->pulse -= math_floor(l->pulse);
    l->rot0.y -= math_floor(l->rot0.y);
    l->rot0.z -= math_floor(l->rot0.z);
    l->speed.x -= math_floor(l->speed.x);
    l->speed.y -= math_floor(l->speed.y);
    l->speed.z -= math_floor(l->speed.z);
}
