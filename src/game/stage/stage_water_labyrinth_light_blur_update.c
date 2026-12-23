/* @unit 8c089100-8c0892c0 -round=zero -speed */
#include "game/stage_task.h"

typedef struct { int unk_00[11]; short unk_2C, unk_2E; int unk_30; short unk_34, unk_36; int unk_38; short unk_3C, unk_3E; int unk_40[5]; short brightness; } Shape;
typedef struct {
    int unk_000[2];
    float phase_x;
    float phase_y;
    float phase_z;
    Shape *source2;
    Shape *target2;
    Shape *source;
    Shape *target;
} Effect;

extern Effect *g_task_current_work;
extern float rand_lfsr_unit(void);        /* random, 0 to 1 */
extern float rand_lcg_unit(void);
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern int rand(void);
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

void stage_water_labyrinth_light_blur_update(void)
{
    Effect *work = g_task_current_work;
    float x, y, z;
    Shape *source, *target;

    x = work->phase_x;
    y = work->phase_y;
    z = work->phase_z;
    x += rand_lfsr_unit() * 0.014142136f;
    y += (rand() & 0x7FFF) * 6.8241456e-8f;
    z += rand_lcg_unit() * 0.0017320508f;
    x -= math_floor(x);
    y -= math_floor(y);
    z -= math_floor(z);
    work->phase_x = x;
    work->phase_y = y;
    work->phase_z = z;
    source = work->source;
    target = work->target;
    x = (math_sin_turns(x) + 0.3141592f) * 1024.0f;
    y = (math_sin_turns(y) + 0.2449489f) * 1024.0f;
    z = (math_sin_turns(z) + 0.3316625f) * 2048.0f;
    target->unk_2E = source->unk_2E + x;
    target->unk_36 = source->unk_36 + y;
    target->unk_3E = source->unk_3E + z;
    target->brightness = (math_sin_turns(x - y + z) + 1.0f) * 16.0f;
    source = work->source2;
    x *= 0.5f;
    y *= 0.5f;
    z *= 0.5f;
    target = work->target2;
    target->unk_2E = source->unk_2E + x;
    target->unk_36 = source->unk_36 + y;
    target->unk_3E = source->unk_3E + z;
}
