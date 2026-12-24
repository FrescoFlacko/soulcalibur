/* @unit 8c0861a0-8c086400 @fill NOP:00 -round=zero -speed */
/* Creates the swaying banners. */
#include "game/stage_task.h"

typedef struct {
    int kind;
    int unk_004;
    float place[3];
    float unk_014;
    float unk_018[3];
    float unk_024;
    float unk_028[3];
    float unk_034;
    float unk_038;
    float unk_03C;
    float unk_040;
    int unk_044[3];
    short unk_050;
    short unk_052;
    float rot_x;
    float rot_y;
    float rot_z;
    int unk_060[5];
    float unk_074;
    float unk_078;
    float tilt_phase;
    int unk_080;
    float base_rot_y;
    int unk_088;
    float unk_08C;
} Effect;

extern Task *g_task_current;
extern Effect *g_task_current_work;
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern float math_cos_turns(float angle);
extern void math_mtx_rot_zyx_inverse(Mtx *matrix, float x, float y, float z);
extern float g_banner_sway_amounts[];
extern void texture_free_stage_pages(void *caller);
extern int task_adjust_pool_count(int count);
extern int task_pool_init(void *caller, int size);
extern void wind_init_calm(void);
extern int stage_objects_create(int block, char *data);
extern char g_stage_banner_objects[];

#define SIZE_SWAY 0.4f
#define ROT_Z_SWAY 0.0138888881f
#define ROT_Y_SWAY 0.016666666f
#define TILT_PHASE_STEP_LEAST 0.0021f
#define TILT_PHASE_STEP_RANGE 0.0035f
#define TILT_PHASE_STEP 0.0011f

void stage_object_banner_sway_update(void)
{
    Effect *work = g_task_current_work;
    float angle, tilt, size;

    angle = work->unk_08C;
    angle += 0.0007f + rand_lfsr_unit() * 0.001f;
    angle -= math_floor(angle);
    work->unk_08C = angle;
    size = (math_cos_turns(angle) + 1.0f) * SIZE_SWAY;
    angle = work->unk_074;
    angle += 0.0011f + rand_lfsr_unit() * 0.0023f;
    angle -= math_floor(angle);
    work->unk_074 = angle;
    work->rot_z = math_sin_turns(angle) * size * ROT_Z_SWAY;
    angle = work->unk_078;
    angle -= 0.0007f + rand_lfsr_unit() * 0.0011f;
    angle -= math_floor(angle);
    work->unk_078 = angle;
    work->rot_y = work->base_rot_y + math_sin_turns(angle) * (0.5f + size * 0.5f) * ROT_Y_SWAY;
    math_mtx_rot_zyx_inverse((Mtx *)work->place, work->rot_x, work->rot_y, work->rot_z);
    work->tilt_phase += TILT_PHASE_STEP_LEAST + rand_lfsr_unit() * TILT_PHASE_STEP_RANGE;
    tilt = math_sin_turns(work->tilt_phase);
    if (tilt < 0) {
        work->tilt_phase += TILT_PHASE_STEP;
        tilt *= 0.5f;
    }
    work->unk_014 = tilt * size;
    work->unk_024 = 1.0f;
    work->unk_034 = 1.0f;
}

void stage_object_banner_sway_init(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;

    work->unk_08C = work->tilt_phase = g_banner_sway_amounts[work->kind];
    work->unk_074 = work->rot_z;
    work->base_rot_y = work->rot_y;
    work->rot_z = 0;
    work->unk_050 = 1;
    stage_object_banner_sway_update();
    task->callbacks[0] = (int)stage_object_banner_sway_update;
}

#define TASK_POOL_SIZE 20

int stage_banners_setup(void *caller)
{
    volatile int block;

    texture_free_stage_pages(caller);
    block = task_pool_init(caller, block = task_adjust_pool_count(TASK_POOL_SIZE));
    wind_init_calm();
    return stage_objects_create(block, g_stage_banner_objects);
}
