/* @unit 8c087960-8c087b00 -round=zero -speed */
/* Runs the lamps. */
#include "game/stage_task.h"

typedef struct {
    int unk_000[2];
    float glow;
    int unk_00C[7];
    float scale_x;
    float scale_y;
    int unk_030[7];
    int tsp;
    int unk_050;
    short unk_054;
    char unk_056;
    unsigned char alpha;
    int unk_058[4];
    float phase0;
    float phase1;
    float base_x;
    float base_y;
} Effect;

extern Task *g_task_current;
extern Effect *g_task_current_work;
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern int rand(void);
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
extern void math_get_last_cos(void);
extern void task_run_all(void);
extern void math_load_matrix_and_translate(void *work, void *data);
extern char g_view_matrix[], g_vec4_origin[];

void stage_lamp_group_task(void)
{
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

#define ALPHA_LEAST 0.75f
#define SCALE_X_MIDDLE 0.95f
#define SCALE_X_SWAY 0.08f
#define GLOW_LIMIT 0.1f

void stage_lamp_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    float first, second, sway;

    second = work->phase0;
    second += 0.035f + rand_lfsr_unit() * 0.045f;
    second -= math_floor(second);
    first = second;
    work->phase0 = first;
    work->alpha = (ALPHA_LEAST + (math_sin_turns(first) + 1.0f) * 0.125f) * 255.0f;
    second = work->phase1;
    second -= 0.04f + RANDOM(0.03f);
    second -= math_floor(second);
    work->phase1 = second;
    first -= second;
    work->scale_x = work->scale_y = SCALE_X_MIDDLE + math_sin_turns(second) * SCALE_X_SWAY;
    sway = math_sin_turns(first);
    math_get_last_cos();
    task->pos.y = work->base_y + sway * 0.015f;
    task->pos.x = work->base_x + sway * 0.0075f;
    if (work->glow > GLOW_LIMIT)
        work->tsp = 0x8491A0D2;
    else
        work->tsp = 0x849180D2;
}

void stage_lamp_night_update(void)
{
    task_run_all();
}
