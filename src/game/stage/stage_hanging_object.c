/* @unit 8c071588-8c0717e0 -round=zero -speed */
/* A hanging object that sways; others can hang from it. */
#include "game/stage_object.h"

#define PHASE_STEP_RANGE 0.002f
#define PHASE_STEP_LEAST 0.0003f
#define SPEED_Y_STEP_RANGE 0.004f
#define SPEED_Y_STEP_LEAST 0.001f
#define SPEED_X_STEP_RANGE 0.0009f
#define SPEED_X_STEP_LEAST 0.0003f
#define SPEED_Z_STEP_RANGE 0.0018f
#define SPEED_Z_STEP_LEAST 0.0009f
#define PHASE_SWAY 0.1f
#define ROT_X_SWAY 0.004f
#define ROT_Y_SWAY 0.015f
#define ROT_Z_SWAY 0.007f
#define SPEED_X_SWAY 0.014f
#define SPEED_Y_SWAY 0.119f
#define SPEED_Z_SWAY 0.017f

/* Sways a branch; the leaves on it hang from its matrix. */
void stage_hanging_object_update(void)
{
    LeafTask *leaf_task = g_task_current;
    Leaf *leaf = g_task_current_work;
    Matrix m; /* neither is used */
    Vec4 v;
    leaf->phase += rand_lfsr_unit() * PHASE_STEP_RANGE + PHASE_STEP_LEAST;
    leaf->speed.y += rand_lfsr_unit() * SPEED_Y_STEP_RANGE + SPEED_Y_STEP_LEAST;
    leaf->speed.x += rand_lfsr_unit() * SPEED_X_STEP_RANGE + SPEED_X_STEP_LEAST;
    leaf->speed.z += rand_lfsr_unit() * SPEED_Z_STEP_RANGE + SPEED_Z_STEP_LEAST;
    leaf->m.t.y = leaf_task->pos.y + math_sin_turns(leaf->phase) * PHASE_SWAY - 0.05f;
    if (!leaf->parent) {
        Leaf **slot = (Leaf **)(leaf_task->owner + 64);
        *slot = leaf;
        leaf->rot.x = leaf->rot0.x + math_sin_turns(leaf->speed.x) * ROT_X_SWAY;
        leaf->rot.y = leaf->rot0.y + math_sin_turns(leaf->speed.y) * ROT_Y_SWAY;
        leaf->rot.z = leaf->rot0.z + math_sin_turns(leaf->speed.z) * ROT_Z_SWAY;
        math_mtx_rot_zyx_inverse(&leaf->m, leaf->rot.x, leaf->rot.y, leaf->rot.z);
    } else {
        leaf->m.t.x = leaf_task->pos.x;
        leaf->m.t.y = leaf_task->pos.y;
        leaf->m.t.z = leaf_task->pos.z;
        math_mtx_rot_zyx_inverse(&leaf->m,
                                 leaf->rot.x + math_sin_turns(leaf->speed.x) * SPEED_X_SWAY,
                                 leaf->rot.y + math_sin_turns(leaf->speed.y) * SPEED_Y_SWAY,
                                 leaf->rot.z + math_sin_turns(leaf->speed.z) * SPEED_Z_SWAY);
        math_mtx_mul(&leaf->m, leaf->parent, &leaf->m);
    }
}

/* The first call: remembers the angles. */
void stage_hanging_object_init(void)
{
    LeafTask *leaf_task = g_task_current;
    Leaf *leaf = g_task_current_work;
    leaf->rot0.x = leaf->rot.x;
    leaf->rot0.y = leaf->rot.y;
    leaf->rot0.z = leaf->rot.z;
    leaf_task->update = stage_hanging_object_update;
    stage_hanging_object_update();
}
