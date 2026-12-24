/* @unit 8c06ab20-8c06ad20 -round=zero -speed */
/* Stage object that pulses on its parent. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char unk_00[32];
    Vec3 pos;
} Task;
typedef struct {
    Vec3 x;
    float xw;
    Vec3 y;
    float yw;
    Vec3 z;
    float zw;
    Vec3 t;
    float tw;
} Matrix;
typedef struct {
    int unk_00, unk_04;
    Matrix m;
    int unk_48;
    void *parent;
    short unk_50, flip;
    Vec3 rot;
    Vec3 speed;
    int unk_6C, unk_70;
    float phase, pulse;
} Leaf;
extern Task *g_task_current;
extern Leaf *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void), math_sin_turns(float), math_floor(float);
extern void math_mtx_rot_zyx_inverse(Matrix *, float, float, float),
    math_mtx_mul(Matrix *, void *, Matrix *);

#define PHASE_STEP_RANGE 0.02f
#define PHASE_STEP_LEAST 0.003f
#define SPEED_X_STEP_RANGE 0.003f
#define SPEED_X_STEP_LEAST 0.001f
#define SPEED_Z_STEP_RANGE 0.006f
#define SPEED_Z_STEP_LEAST 0.003f
#define PHASE_SWAY 0.15f
#define PULSE_STEP_RANGE 0.256f
#define PULSE_STEP_LEAST 0.013f

/* An object that hangs from its parent and pulses. */
void stage_object_pulse_on_parent(void)
{
    float s;
    Matrix local; /* neither is used */
    Vec4 v;
    Task *task = g_task_current;
    Leaf *leaf = g_task_current_work;
    leaf->phase += rand_lfsr_unit() * PHASE_STEP_RANGE + PHASE_STEP_LEAST;
    leaf->speed.x += rand_lfsr_unit() * SPEED_X_STEP_RANGE + SPEED_X_STEP_LEAST;
    leaf->speed.z += rand_lfsr_unit() * SPEED_Z_STEP_RANGE + SPEED_Z_STEP_LEAST;
    leaf->m.t.y = task->pos.y + math_sin_turns(leaf->phase) * PHASE_SWAY - 0.085f;
    leaf->flip = 1;
    leaf->m.t.x = task->pos.x;
    leaf->m.t.y = task->pos.y;
    leaf->m.t.z = task->pos.z;
    math_mtx_rot_zyx_inverse(&leaf->m, leaf->rot.x, leaf->rot.y, leaf->rot.z);
    leaf->pulse += rand_lfsr_unit() * PULSE_STEP_RANGE + PULSE_STEP_LEAST;
    s = (math_sin_turns(leaf->pulse) + 1.0f) * 0.6f;
    leaf->m.z.x *= s;
    leaf->m.z.y *= s;
    leaf->m.z.z *= s;
    s = 1.0f + math_sin_turns((float)(rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT) * 0.01f;
    leaf->m.x.x *= s;
    leaf->m.x.y *= s;
    leaf->m.x.z *= s;
    math_mtx_mul(&leaf->m, leaf->parent, &leaf->m);
    leaf->phase -= math_floor(leaf->phase);
    leaf->pulse -= math_floor(leaf->pulse);
    leaf->speed.x -= math_floor(leaf->speed.x);
    leaf->speed.z -= math_floor(leaf->speed.z);
}
