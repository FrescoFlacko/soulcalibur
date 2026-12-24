/* @unit 8c06a080-8c06a460 -round=zero -speed */
/* Stage object that waves like a flag. */
#include "game/stage_object.h"
#include "game/sc_gameplay_defs.h"

#define PULSE_STEP_RANGE 0.004f
#define PULSE_STEP_LEAST 0.0005f
#define PHASE_STEP_RANGE 0.005f
#define PHASE_STEP_LEAST 0.001f
#define SPEED_Y_STEP_RANGE 0.007f
#define SPEED_Y_STEP_LEAST 0.001f
#define SPEED_X_STEP_RANGE 2.6856288e-06f
#define SPEED_X_STEP_LEAST 0.0013f
#define SPEED_Z_STEP_RANGE 0.078f
#define SPEED_Z_STEP_LEAST 0.0075f
#define ROT0_Z_STEP_RANGE 3.357036e-07f
#define ROT0_Z_STEP_OFFSET 0.0017f
#define PHASE_SWAY 0.03f
#define SPEED_Y_SWAY 0.03f
#define STRETCH_PHASE_STEP_RANGE 0.001f
#define STRETCH_PHASE_STEP_LEAST 0.0005f
#define STRETCH_PHASE_SWAY 0.25f
#define SCALE_PHASE_STEP_RANGE 0.075f
#define SCALE_PHASE_STEP_LEAST 0.033f
#define ROT0_X_STEP_RANGE 0.0011f
#define ROT0_X_STEP_LEAST 0.0011f
#define ROT0_X_SWAY 0.1f

/* A flag: gusts swing it, and it stretches and folds as they pass. */
void stage_object_flag_wave(void)
{
    LeafTask *leaf_task = g_task_current;
    Leaf *leaf = g_task_current_work;
    Matrix *m;
    float gust, s, k;
    leaf->pulse += rand_lfsr_unit() * PULSE_STEP_RANGE + PULSE_STEP_LEAST;
    math_sin_turns(leaf->pulse);
    leaf->phase += rand_lfsr_unit() * PHASE_STEP_RANGE + PHASE_STEP_LEAST;
    leaf->speed.y += rand_lfsr_unit() * SPEED_Y_STEP_RANGE + SPEED_Y_STEP_LEAST;
    leaf->speed.x += (float)(rand() & SC_RAND_MAX) * SPEED_X_STEP_RANGE + SPEED_X_STEP_LEAST;
    leaf->speed.z += rand_lfsr_unit() * SPEED_Z_STEP_RANGE + SPEED_Z_STEP_LEAST;
    leaf->unk_8C *= rand_lfsr_unit() * 0.01f;
    leaf->rot0.z += (float)(rand() & SC_RAND_MAX) * ROT0_Z_STEP_RANGE - ROT0_Z_STEP_OFFSET;
    gust = (math_cos_turns(leaf->rot0.z) + 1.0f) * 0.5f;
    leaf->m.t.y = leaf_task->pos.y + math_sin_turns(leaf->phase) * PHASE_SWAY;
    m = &leaf->m;
    m->t.x = leaf_task->pos.x;
    m->t.z = leaf_task->pos.z;
    math_mtx_rot_yzx_inverse(m, math_sin_turns(leaf->speed.x) * (1.0f - gust * 0.7f) * 0.0323f,
                             leaf->rot.y + math_sin_turns(leaf->speed.y) * SPEED_Y_SWAY,
                             leaf->rot.z + gust * (math_sin_turns(leaf->unk_8C) * 0.03f + 0.06f) +
                                 0.015f);
    leaf->stretch_phase -= rand_lfsr_unit() * STRETCH_PHASE_STEP_RANGE + STRETCH_PHASE_STEP_LEAST;
    s = fabsf(math_sin_turns(leaf->stretch_phase) * STRETCH_PHASE_SWAY) + 0.85f;
    m->z.x *= s;
    m->z.y *= s;
    m->z.z *= s;
    leaf->scale_phase += rand_lfsr_unit() * SCALE_PHASE_STEP_RANGE + SCALE_PHASE_STEP_LEAST;
    leaf->scale_phase -= math_floor(leaf->scale_phase);
    k = math_sin_turns(leaf->scale_phase) * (2.0f - s);
    m->x.x *= k;
    m->x.y *= k;
    m->x.z *= k;
    leaf->rot0.x += rand_lfsr_unit() * ROT0_X_STEP_RANGE + ROT0_X_STEP_LEAST;
    leaf->rot0.x -= math_floor(leaf->rot0.x);
    k = 1.0f + math_sin_turns(leaf->rot0.x) * ROT0_X_SWAY;
    m->y.x *= k;
    m->y.y *= k;
    m->y.z *= k;
    math_mtx_mul(m, leaf->parent, m);
    leaf->stretch_phase -= math_floor(leaf->stretch_phase);
    leaf->phase -= math_floor(leaf->phase);
    leaf->pulse -= math_floor(leaf->pulse);
    leaf->rot0.z -= math_floor(leaf->rot0.z);
    leaf->unk_8C -= math_floor(leaf->unk_8C);
    leaf->speed.x -= math_floor(leaf->speed.x);
    leaf->speed.y -= math_floor(leaf->speed.y);
    leaf->speed.z -= math_floor(leaf->speed.z);
}
