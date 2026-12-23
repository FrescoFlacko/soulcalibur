/* @unit 8c081d20-8c081f00 -round=zero -speed */
#include "game/stage_task.h"

typedef struct {
    int unk_000[2];
    float place[3];
    float unk_014;
    float unk_018[3];
    float unk_024;
    float unk_028[3];
    float unk_034;
    float x;
    float y;
    float z;
    int unk_044[2];
    Mtx *parent_matrix;
    short unk_050;
    short unk_052;
    float rot_x;
    float rot_y;
    float rot_z;
    float phase_x;
    float phase_y;
    int unk_068[2];
    float swell_phase;
    float width_phase;
} Effect;

extern Task *g_task_current;
extern Effect *g_task_current_work;
extern float rand_lfsr_unit(void);        /* random, 0 to 1 */
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern void math_mtx_rot_zyx(Mtx *matrix, float x, float y, float z);
extern void math_mtx_mul(Mtx *target, Mtx *left, Mtx *right);
extern void math_load_matrix_and_translate(void *work, void *data);
extern char g_view_matrix[], g_vec4_origin[];

void stage_fortress_view_task(void)
{
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

void stage_object_sail_swell_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    float width;

    work->swell_phase += 0.003f + rand_lfsr_unit() * 0.002f;
    work->width_phase -= 0.001f + rand_lfsr_unit() * 0.001f;
    work->phase_x += 0.003f + rand_lfsr_unit() * 0.005f;
    work->phase_y -= 0.003f + rand_lfsr_unit() * 0.005f;
    work->swell_phase -= math_floor(work->swell_phase);
    work->width_phase -= math_floor(work->width_phase);
    work->phase_x -= math_floor(work->phase_x);
    work->phase_y -= math_floor(work->phase_y);
    work->unk_050 = 1;
    math_mtx_rot_zyx((Mtx *)work->place, work->rot_x + math_sin_turns(work->phase_x) * 0.005f,
                 work->rot_y + math_sin_turns(work->phase_y) * 0.005f, work->rot_z);
    work->x = task->pos.x;
    work->y = task->pos.y;
    work->z = task->pos.z;
    math_mtx_mul((Mtx *)((char *)work + 8), work->parent_matrix, (Mtx *)work->place);
    width = 0.4f + (math_sin_turns(work->width_phase) + 1.0f) * 0.3f;
    work->unk_014 = 1.0f;
    work->unk_024 = 1.0f;
    work->unk_034 = (0.5f + (math_sin_turns(work->swell_phase) + 1.0f) * 0.25f) * width;
}
