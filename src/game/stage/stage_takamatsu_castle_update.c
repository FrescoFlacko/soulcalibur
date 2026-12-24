/* @unit 8c083920-8c083ae0 -round=zero -speed */
/* Per-frame update of Takamatsu Castle. */
#include "game/stage_task.h"

typedef struct {
    int unk_000[2];
    int place[4];
    float up_x, up_y, up_z;
    int unk_024[5];
    float x, y, z;
    int unk_044;
    int unk_048[3];
    float rot_x;
    float rot_y;
    float rot_z;
    float phase0;
    float phase1;
    float phase2;
} Effect;
typedef struct {
    float x, y, z, w;
} Vec4;

extern Task *g_task_current;
extern Effect *g_task_current_work;
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern void math_mtx_rot_zyx_inverse(Mtx *matrix, float x, float y, float z);
extern void task_run_all(void);
extern int syTmrGenGetCount(void);
extern int rand(void);
extern void rand_lfsr(void);

#define SCALE_MIDDLE 0.93f
#define SCALE_SWAY 0.0195f
#define OTHER_MIDDLE 0.97f
#define OTHER_SWAY 0.0123f

void stage_object_scale_x_flicker(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    float angle, scale, other;

    angle = work->phase0;
    angle += rand_lfsr_unit() * 0.0713f;
    angle -= math_floor(angle);
    work->phase0 = angle;
    scale = SCALE_MIDDLE + math_sin_turns(angle) * SCALE_SWAY;
    angle = work->phase1;
    angle -= -(rand_lfsr_unit() * 0.0877f);
    angle -= math_floor(angle);
    work->phase1 = angle;
    other = OTHER_MIDDLE + math_sin_turns(angle) * OTHER_SWAY;
    angle = work->phase2;
    angle -= -(rand_lfsr_unit() * 0.0393f);
    angle -= math_floor(angle);
    work->phase2 = angle;
    math_sin_turns(angle);
    scale *= other;
    math_mtx_rot_zyx_inverse((Mtx *)work->place, work->rot_x, work->rot_y, work->rot_z);
    work->x = task->pos.x;
    work->z = task->pos.z;
    work->y = task->pos.y;
    work->up_x *= scale;
    work->up_y *= scale;
    work->up_z *= scale;
}

/* Step both generators a time-dependent number of times. */
void stage_takamatsu_castle_update(void)
{
    int i;

    task_run_all();
    for (i = 63 & syTmrGenGetCount(); i > 0; i--) {
        rand_lfsr();
        rand();
    }
}

void math_vec4_swap(Vec4 *a, Vec4 *b)
{
    float x = a->x, y = a->y, z = a->z, w = a->w;

    a->x = b->x;
    a->y = b->y;
    a->z = b->z;
    a->w = b->w;
    b->x = x;
    b->y = y;
    b->z = z;
    b->w = w;
}
