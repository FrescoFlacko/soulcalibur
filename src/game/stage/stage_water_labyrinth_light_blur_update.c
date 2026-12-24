/* @unit 8c089100-8c0892c0 -round=zero -speed */
/* Moves the light over the Water Labyrinth. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    int unk_00[11];
    short unk_2C, unk_2E;
    int unk_30;
    short unk_34, unk_36;
    int unk_38;
    short unk_3C, unk_3E;
    int unk_40[5];
    short brightness;
} Shape;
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
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float rand_lcg_unit(void);
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern int rand(void);
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

#define X_STEP_RANGE 0.014142136f
#define Y_STEP_RANGE 6.8241456e-8f
#define Z_STEP_RANGE 0.0017320508f
#define X_MIDDLE 0.3141592f
#define X_SWAY 1024.0f
#define Y_MIDDLE 0.2449489f
#define Y_SWAY 1024.0f
#define Z_MIDDLE 0.3316625f
#define Z_SWAY 2048.0f
#define BRIGHTNESS_SWAY 16.0f

void stage_water_labyrinth_light_blur_update(void)
{
    Effect *work = g_task_current_work;
    float x, y, z;
    Shape *source, *target;

    x = work->phase_x;
    y = work->phase_y;
    z = work->phase_z;
    x += rand_lfsr_unit() * X_STEP_RANGE;
    y += (rand() & SC_RAND_MAX) * Y_STEP_RANGE;
    z += rand_lcg_unit() * Z_STEP_RANGE;
    x -= math_floor(x);
    y -= math_floor(y);
    z -= math_floor(z);
    work->phase_x = x;
    work->phase_y = y;
    work->phase_z = z;
    source = work->source;
    target = work->target;
    x = (math_sin_turns(x) + X_MIDDLE) * X_SWAY;
    y = (math_sin_turns(y) + Y_MIDDLE) * Y_SWAY;
    z = (math_sin_turns(z) + Z_MIDDLE) * Z_SWAY;
    target->unk_2E = source->unk_2E + x;
    target->unk_36 = source->unk_36 + y;
    target->unk_3E = source->unk_3E + z;
    target->brightness = (math_sin_turns(x - y + z) + 1.0f) * BRIGHTNESS_SWAY;
    source = work->source2;
    x *= 0.5f;
    y *= 0.5f;
    z *= 0.5f;
    target = work->target2;
    target->unk_2E = source->unk_2E + x;
    target->unk_36 = source->unk_36 + y;
    target->unk_3E = source->unk_3E + z;
}
