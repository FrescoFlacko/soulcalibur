/* @unit 8c081f00-8c082100 -round=zero -speed */
/* Stage objects that move like a sail filling and furling. */
#include "game/stage_task.h"

typedef struct {
    int unk_000[2];
    Vec3 place; /* 0x08 */
    float unk_014;
    int unk_018[3];
    float unk_024;
    int unk_028[3];
    float unk_034;
    Vec3 at; /* 0x38 */
    int unk_044[2];
    Mtx *turn; /* 0x4C */
    short unk_050;
    float rot_x, rot_y, rot_z;
    float turn_c, turn_d; /* 0x60 */
    int unk_068[2];
    float turn_a, turn_b; /* 0x70 */
} Effect;

extern Task *g_task_current;
extern Effect *g_task_current_work;
extern float rand_lfsr_unit(void);
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern void math_mtx_rot_zyx(Mtx *matrix, float x, float y, float z);
extern void math_mtx_mul(Mtx *from, Mtx *by, Mtx *to);
extern void stage_object_sail_swell_update(void);

#define TURN_A_STEP_RANGE 0.002f
#define TURN_A_STEP_LEAST 0.003f
#define TURN_B_STEP_RANGE 0.001f
#define TURN_B_STEP_LEAST 0.001f
#define TURN_C_STEP_RANGE 0.005f
#define TURN_C_STEP_LEAST 0.003f
#define TURN_D_STEP_RANGE 0.005f
#define TURN_D_STEP_LEAST 0.003f

/* Something that swells and turns on four slow waves. */
void stage_object_sail_furl_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    float a;

    work->turn_a += rand_lfsr_unit() * TURN_A_STEP_RANGE + TURN_A_STEP_LEAST;
    work->turn_b -= rand_lfsr_unit() * TURN_B_STEP_RANGE + TURN_B_STEP_LEAST;
    work->turn_c += rand_lfsr_unit() * TURN_C_STEP_RANGE + TURN_C_STEP_LEAST;
    work->turn_d -= rand_lfsr_unit() * TURN_D_STEP_RANGE + TURN_D_STEP_LEAST;
    work->turn_a -= math_floor(work->turn_a);
    work->turn_b -= math_floor(work->turn_b);
    work->turn_c -= math_floor(work->turn_c);
    work->turn_d -= math_floor(work->turn_d);
    work->unk_050 = 1;
    math_mtx_rot_zyx((Mtx *)&work->place, work->rot_x, work->rot_y, work->rot_z);
    work->at.x = task->pos.x;
    work->at.y = task->pos.y;
    work->at.z = task->pos.z;
    math_mtx_mul((Mtx *)&work->place, work->turn, (Mtx *)&work->place);
    a = (math_sin_turns(work->turn_b) + 1.0f) * 1.2f + -0.2f;
    work->unk_024 = work->unk_034 = 1.0f;
    work->unk_014 = ((math_sin_turns(work->turn_a) + 0.25f) * 0.45f + 0.5f) * a;
}

/* Changes to the steady state. */
void stage_object_sail_furl_init(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    work->turn_a = work->rot_z;
    work->rot_z = 0.0f;
    work->rot_y = 0.055f;
    task->callbacks[0] = (int)stage_object_sail_furl_update;
}

/* Changes to the first state. */
void stage_object_sail_swell_init(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    work->turn_a = work->rot_z;
    work->rot_z = 0.0f;
    task->callbacks[0] = (int)stage_object_sail_swell_update;
}
