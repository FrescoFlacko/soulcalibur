/* @unit 8c069da0-8c06a080 -round=zero -speed */
#include "game/stage_object.h"

/* A branch that sways, and when it hangs from another one also breathes. */
void stage_object_sway_breathing(void)
{
    LeafTask *t = g_task_current;
    Leaf *l = g_task_current_work;
    Matrix *m;
    float a, s;
    l->pulse += rand_lfsr_unit() * 0.004f + 0.0005f;
    a = math_sin_turns(l->pulse) * 0.008f + 0.017f;
    l->phase += rand_lfsr_unit() * 0.005f + 0.001f;
    l->speed.y += rand_lfsr_unit() * 0.007f + 0.001f;
    l->speed.x += rand_lfsr_unit() * 0.002f + 0.0007f;
    l->speed.z += rand_lfsr_unit() * 0.002f + 0.0015f;
    l->m.t.y = t->pos.y + math_sin_turns(l->phase) * 0.03f;
    if (!l->parent) {
        math_mtx_rot_zyx_inverse(&l->m, l->rot.x + math_sin_turns(l->speed.x) * 0.0017f,
                     l->rot.y + math_sin_turns(l->speed.y) * a, l->rot.z + math_sin_turns(l->speed.z) * 0.0022f);
    } else {
        m = &l->m;
        m->t.x = t->pos.x;
        m->t.y = t->pos.y;
        m->t.z = t->pos.z;
        math_mtx_rot_zyx_inverse(m, l->rot.x + math_sin_turns(l->speed.x) * 0.0017f,
                     l->rot.y + math_sin_turns(l->speed.y) * a, l->rot.z + math_sin_turns(l->speed.z) * 0.0022f);
        math_mtx_mul(m, l->parent, m);
        l->scale_phase += rand_lfsr_unit() * 0.015f + 0.003f;
        s = (math_sin_turns(l->scale_phase) + 1.0f) * 0.4f;
        m->z.x *= s;
        m->z.y *= s;
        m->z.z *= s;
        l->stretch_phase -= rand_lfsr_unit() * 0.004f + 0.0005f;
        s = 1.0f + math_sin_turns(l->scale_phase) * 0.02f;
        m->x.x *= s;
        m->x.y *= s;
        m->x.z *= s;
    }
    l->phase -= math_floor(l->phase);
    l->pulse -= math_floor(l->pulse);
    l->scale_phase -= math_floor(l->scale_phase);
    l->speed.x -= math_floor(l->speed.x);
    l->speed.y -= math_floor(l->speed.y);
    l->speed.z -= math_floor(l->speed.z);
}
