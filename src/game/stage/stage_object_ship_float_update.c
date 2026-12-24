/* @unit 8c082100-8c082300 -round=zero -speed */
/* Stage object that floats like a ship. */
#include "game/stage_task.h"

typedef struct {
    int unk_000[2];
    float place[12]; /* 0x08 */
    Vec3 at; /* 0x38 */
    int unk_044[4];
    float pitch, yaw, roll; /* 0x54 */
    float turn_x, turn_y, turn_z; /* 0x60 */
    int unk_06C;
    float turn_a, turn_b; /* 0x70 */
} Effect;

extern Task *g_task_current;
extern Effect *g_task_current_work;
extern float rand_lfsr_unit(void);
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern float math_cos_turns(float angle);
extern void math_mtx_rot_zyx(Mtx *matrix, float x, float y, float z);

#define TURN_A_STEP_RANGE 0.005f
#define TURN_A_STEP_LEAST 0.001f
#define TURN_A_SWAY 0.25f
#define TURN_B_STEP_RANGE 0.0002f
#define TURN_B_STEP_LEAST 0.0002f
#define TURN_B_SWAY 5.0f
#define TURN_X_STEP_RANGE 0.002f
#define TURN_X_STEP_LEAST 0.0005f
#define TURN_Z_STEP_RANGE 0.002f
#define TURN_Z_STEP_LEAST 0.0005f
#define TURN_Y_STEP_RANGE 0.0001f
#define TURN_Y_STEP_LEAST 0.00005f
#define TURN_X_SWAY 0.002f
#define TURN_Y_SWAY 0.03f
#define TURN_Z_SWAY 0.002f

/* Something afloat: it circles its place and rocks on three axes. */
void stage_object_ship_float_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;

    work->turn_a += rand_lfsr_unit() * TURN_A_STEP_RANGE + TURN_A_STEP_LEAST;
    work->at.y = task->pos.y + math_sin_turns(work->turn_a) * TURN_A_SWAY + 0.25f;
    work->turn_b -= rand_lfsr_unit() * TURN_B_STEP_RANGE + TURN_B_STEP_LEAST;
    work->at.z = task->pos.z - math_cos_turns(work->turn_b) * 1.0f;
    work->at.x = task->pos.x - math_cos_turns(work->turn_b) * TURN_B_SWAY + -5.0f;
    work->turn_x += rand_lfsr_unit() * TURN_X_STEP_RANGE + TURN_X_STEP_LEAST;
    work->turn_z -= rand_lfsr_unit() * TURN_Z_STEP_RANGE + TURN_Z_STEP_LEAST;
    work->turn_y -= rand_lfsr_unit() * TURN_Y_STEP_RANGE + TURN_Y_STEP_LEAST;
    work->turn_y -= math_floor(work->turn_y);
    work->turn_z -= math_floor(work->turn_z);
    work->turn_x -= math_floor(work->turn_x);
    work->turn_b -= math_floor(work->turn_b);
    work->turn_a -= math_floor(work->turn_a);
    math_mtx_rot_zyx((Mtx *)work->place, work->pitch + math_sin_turns(work->turn_x) * TURN_X_SWAY,
                     work->yaw + math_sin_turns(work->turn_y) * TURN_Y_SWAY,
                     work->roll + math_cos_turns(work->turn_z) * TURN_Z_SWAY);
}
