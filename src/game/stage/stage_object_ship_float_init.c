/* @unit 8c082300-8c082420 -round=zero -speed */
/* Start of a floating ship, and a flickering object. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    int unk_000[21];
    short unk_054;
    char unk_056;
    unsigned char alpha;
    int unk_058[2];
    float phase0;
    float phase1;
    float phase2;
    int unk_06C;
    float flicker_phase0;
    float flicker_phase1;
} Effect;

extern Task *g_task_current;
extern Effect *g_task_current_work;
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern int rand(void);
extern void stage_object_ship_float_update(void);

void stage_object_ship_float_init(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;

    work->phase1 = rand_lfsr_unit();
    work->phase2 = (rand() & SC_RAND_MAX) * 3.051851e-5f;
    work->phase0 = rand_lfsr_unit();
    work->flicker_phase1 = (rand() & SC_RAND_MAX) * 3.051851e-5f;
    work->flicker_phase0 = rand_lfsr_unit();
    task->callbacks[0] = (int)stage_object_ship_float_update;
}

#define FIRST_STEP_RANGE 0.18f
#define SECOND_STEP_RANGE 0.05f
#define ALPHA_SWAY 32.0f
#define ALPHA_MIDDLE 64.0f

void stage_object_flicker_alpha(void)
{
    Effect *work = g_task_current_work;
    float first, second;

    first = work->flicker_phase0;
    first += rand_lfsr_unit() * FIRST_STEP_RANGE;
    first -= math_floor(first);
    work->flicker_phase0 = first;
    second = work->flicker_phase1;
    second -= rand_lfsr_unit() * SECOND_STEP_RANGE;
    second -= math_floor(first);
    work->flicker_phase1 = second;
    work->alpha = (math_sin_turns(first) + math_sin_turns(second)) * ALPHA_SWAY + ALPHA_MIDDLE;
}
