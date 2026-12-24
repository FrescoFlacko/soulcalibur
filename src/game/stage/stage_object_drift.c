/* @unit 8c06a640-8c06a900 -round=zero -speed */
/* Stage object that drifts about its place. */
#include "game/stage_object.h"
#include "game/sc_gameplay_defs.h"

#define PHASE_STEP_RANGE 0.02f
#define PHASE_STEP_LEAST 0.003f
#define SPEED_X_STEP_RANGE 0.003f
#define SPEED_X_STEP_LEAST 0.001f
#define SPEED_Z_STEP_RANGE 0.006f
#define SPEED_Z_STEP_LEAST 0.003f
#define ROT0_Y_STEP_RANGE 0.015f
#define ROT0_Y_STEP_LEAST 0.005f
#define ROT0_Z_STEP_RANGE 4.5777763e-07f
#define ROT0_Z_STEP_LEAST 0.005f
#define SPEED_Y_STEP_RANGE 0.01f
#define SPEED_Y_STEP_LEAST 0.005f
#define ROT0_Y_SWAY 0.15f
#define ROT0_Z_SWAY 0.25f
#define PHASE_SWAY 0.07f
#define SPEED_X_SWAY 0.0105f
#define SPEED_Y_SWAY 0.007f
#define SPEED_Z_SWAY 0.0103f

/* An object that drifts about its place, or the mirror image of the one it hangs from. */
void stage_object_drift(void)
{
    LeafTask *leaf_task = g_task_current;
    Leaf *leaf = g_task_current_work;
    Matrix m; /* neither is used */
    Vec4 v;
    leaf->phase += rand_lfsr_unit() * PHASE_STEP_RANGE + PHASE_STEP_LEAST;
    leaf->speed.x += rand_lfsr_unit() * SPEED_X_STEP_RANGE + SPEED_X_STEP_LEAST;
    leaf->speed.z += rand_lfsr_unit() * SPEED_Z_STEP_RANGE + SPEED_Z_STEP_LEAST;
    leaf->flip = 1;
    if (!leaf->parent) {
        leaf->rot0.y += rand_lfsr_unit() * ROT0_Y_STEP_RANGE + ROT0_Y_STEP_LEAST;
        leaf->rot0.z -= (float)(rand() & SC_RAND_MAX) * ROT0_Z_STEP_RANGE + ROT0_Z_STEP_LEAST;
        leaf->speed.y += rand_lfsr_unit() * SPEED_Y_STEP_RANGE + SPEED_Y_STEP_LEAST;
        leaf->m.t.x = leaf_task->pos.x + math_sin_turns(leaf->rot0.y) * ROT0_Y_SWAY;
        leaf->m.t.z = leaf_task->pos.z + math_sin_turns(leaf->rot0.z) * ROT0_Z_SWAY;
        leaf->m.t.y = leaf_task->pos.y + math_sin_turns(leaf->phase) * PHASE_SWAY - 0.115f;
        math_mtx_rot_zyx_inverse(&leaf->m,
                                 leaf->rot.x + math_sin_turns(leaf->speed.x) * SPEED_X_SWAY,
                                 leaf->rot.y + math_sin_turns(leaf->speed.y) * SPEED_Y_SWAY,
                                 leaf->rot.z + math_sin_turns(leaf->speed.z) * SPEED_Z_SWAY);
    } else {
        leaf->m.t.x = leaf->parent->t.x + 0.4f;
        leaf->m.t.y = (-leaf->parent->t.y - 0.94f) * 0.5f - 0.83f;
        leaf->m.t.z = leaf->parent->t.z;
        math_mtx_rot_zyx_inverse(&leaf->m, leaf->rot.x, leaf->rot.y, leaf->rot.z);
    }
    leaf->phase -= math_floor(leaf->phase);
    leaf->pulse -= math_floor(leaf->pulse);
    leaf->rot0.y -= math_floor(leaf->rot0.y);
    leaf->rot0.z -= math_floor(leaf->rot0.z);
    leaf->speed.x -= math_floor(leaf->speed.x);
    leaf->speed.y -= math_floor(leaf->speed.y);
    leaf->speed.z -= math_floor(leaf->speed.z);
}
