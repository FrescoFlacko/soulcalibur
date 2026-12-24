/* @unit 8c069da0-8c06a080 -round=zero -speed */
/* Stage object that sways and breathes. */
#include "game/stage_object.h"

#define PULSE_STEP_RANGE 0.004f
#define PULSE_STEP_LEAST 0.0005f
#define PULSE_SWAY 0.008f
#define PHASE_STEP_RANGE 0.005f
#define PHASE_STEP_LEAST 0.001f
#define SPEED_Y_STEP_RANGE 0.007f
#define SPEED_Y_STEP_LEAST 0.001f
#define SPEED_X_STEP_RANGE 0.002f
#define SPEED_X_STEP_LEAST 0.0007f
#define SPEED_Z_STEP_RANGE 0.002f
#define SPEED_Z_STEP_LEAST 0.0015f
#define PHASE_SWAY 0.03f
#define SPEED_X_SWAY 0.0017f
#define SPEED_Z_SWAY 0.0022f
#define SCALE_PHASE_STEP_RANGE 0.015f
#define SCALE_PHASE_STEP_LEAST 0.003f
#define STRETCH_PHASE_STEP_RANGE 0.004f
#define STRETCH_PHASE_STEP_LEAST 0.0005f
#define SCALE_PHASE_SWAY 0.02f

/* An object that sways, and when it hangs from another one also breathes. */
void stage_object_sway_breathing(void)
{
    LeafTask *leaf_task = g_task_current;
    Leaf *leaf = g_task_current_work;
    Matrix *m;
    float a, s;
    leaf->pulse += rand_lfsr_unit() * PULSE_STEP_RANGE + PULSE_STEP_LEAST;
    a = math_sin_turns(leaf->pulse) * PULSE_SWAY + 0.017f;
    leaf->phase += rand_lfsr_unit() * PHASE_STEP_RANGE + PHASE_STEP_LEAST;
    leaf->speed.y += rand_lfsr_unit() * SPEED_Y_STEP_RANGE + SPEED_Y_STEP_LEAST;
    leaf->speed.x += rand_lfsr_unit() * SPEED_X_STEP_RANGE + SPEED_X_STEP_LEAST;
    leaf->speed.z += rand_lfsr_unit() * SPEED_Z_STEP_RANGE + SPEED_Z_STEP_LEAST;
    leaf->m.t.y = leaf_task->pos.y + math_sin_turns(leaf->phase) * PHASE_SWAY;
    if (!leaf->parent) {
        math_mtx_rot_zyx_inverse(&leaf->m,
                                 leaf->rot.x + math_sin_turns(leaf->speed.x) * SPEED_X_SWAY,
                                 leaf->rot.y + math_sin_turns(leaf->speed.y) * a,
                                 leaf->rot.z + math_sin_turns(leaf->speed.z) * SPEED_Z_SWAY);
    } else {
        m = &leaf->m;
        m->t.x = leaf_task->pos.x;
        m->t.y = leaf_task->pos.y;
        m->t.z = leaf_task->pos.z;
        math_mtx_rot_zyx_inverse(m, leaf->rot.x + math_sin_turns(leaf->speed.x) * SPEED_X_SWAY,
                                 leaf->rot.y + math_sin_turns(leaf->speed.y) * a,
                                 leaf->rot.z + math_sin_turns(leaf->speed.z) * SPEED_Z_SWAY);
        math_mtx_mul(m, leaf->parent, m);
        leaf->scale_phase += rand_lfsr_unit() * SCALE_PHASE_STEP_RANGE + SCALE_PHASE_STEP_LEAST;
        s = (math_sin_turns(leaf->scale_phase) + 1.0f) * 0.4f;
        m->z.x *= s;
        m->z.y *= s;
        m->z.z *= s;
        leaf->stretch_phase -=
            rand_lfsr_unit() * STRETCH_PHASE_STEP_RANGE + STRETCH_PHASE_STEP_LEAST;
        s = 1.0f + math_sin_turns(leaf->scale_phase) * SCALE_PHASE_SWAY;
        m->x.x *= s;
        m->x.y *= s;
        m->x.z *= s;
    }
    leaf->phase -= math_floor(leaf->phase);
    leaf->pulse -= math_floor(leaf->pulse);
    leaf->scale_phase -= math_floor(leaf->scale_phase);
    leaf->speed.x -= math_floor(leaf->speed.x);
    leaf->speed.y -= math_floor(leaf->speed.y);
    leaf->speed.z -= math_floor(leaf->speed.z);
}
