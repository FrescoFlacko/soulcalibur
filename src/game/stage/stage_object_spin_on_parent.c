/* @unit 8c06a900-8c06ab20 -round=zero -speed */
/* Stage object that spins about its parent. */
#include "game/stage_object.h"

#define PHASE_STEP_RANGE 0.02f
#define PHASE_STEP_LEAST 0.003f
#define SPEED_X_STEP_RANGE 0.003f
#define SPEED_X_STEP_LEAST 0.001f
#define SPEED_Z_STEP_RANGE 0.006f
#define SPEED_Z_STEP_LEAST 0.003f
#define PHASE_SWAY 0.15f
#define PULSE_STEP_RANGE 0.256f
#define PULSE_STEP_LEAST 0.013f
#define SPEED_Y_STEP_RANGE 0.02f
#define SPEED_Y_STEP_LEAST 0.011f
#define SPEED_X_SWAY 0.014f
#define SPEED_Y_SWAY 0.031f
#define SPEED_Z_SWAY 0.017f

/* An object that turns on all three axes about its parent's origin. */
void stage_object_spin_on_parent(void)
{
    LeafTask *leaf_task = g_task_current;
    Leaf *leaf = g_task_current_work;
    Matrix m; /* not used */
    Vec4 v;
    leaf->phase += rand_lfsr_unit() * PHASE_STEP_RANGE + PHASE_STEP_LEAST;
    leaf->speed.x += rand_lfsr_unit() * SPEED_X_STEP_RANGE + SPEED_X_STEP_LEAST;
    leaf->speed.z += rand_lfsr_unit() * SPEED_Z_STEP_RANGE + SPEED_Z_STEP_LEAST;
    leaf->m.t.y = leaf_task->pos.y + math_sin_turns(leaf->phase) * PHASE_SWAY - 0.085f;
    leaf->flip = 1;
    leaf->pulse += rand_lfsr_unit() * PULSE_STEP_RANGE + PULSE_STEP_LEAST;
    leaf->speed.y += rand_lfsr_unit() * SPEED_Y_STEP_RANGE + SPEED_Y_STEP_LEAST;
    ld_ext(leaf->parent);
    ftrv(&leaf_task->pos, &v);
    leaf->m.t.x = leaf->m.t.y = leaf->m.t.z = 0.0f;
    math_mtx_rot_zyx_inverse(&leaf->m, leaf->rot.x + math_sin_turns(leaf->speed.x) * SPEED_X_SWAY,
                             leaf->rot.y + math_sin_turns(leaf->speed.y) * SPEED_Y_SWAY,
                             leaf->rot.z + math_sin_turns(leaf->speed.z) * SPEED_Z_SWAY);
    math_mtx_mul(&leaf->m, leaf->parent, &leaf->m);
    leaf->phase -= math_floor(leaf->phase);
    leaf->pulse -= math_floor(leaf->pulse);
    leaf->speed.x -= math_floor(leaf->speed.x);
    leaf->speed.y -= math_floor(leaf->speed.y);
    leaf->speed.z -= math_floor(leaf->speed.z);
}
