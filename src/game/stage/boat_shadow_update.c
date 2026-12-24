/* @unit 8c0836a0-8c083920 -round=zero -speed */
/* The shadow a boat throws on the water. */
#include "game/stage_task.h"

typedef struct {
    int unk_000[6];
    unsigned char blue;
    unsigned char green;
    unsigned char red;
    char unk_01B;
    int unk_01C[31];
    float brightness;
    float phase0;
    float phase2;
    float phase1;
} Effect;

typedef struct {
    int unk_00[28];
    Mtx matrix; /* 0x70, position in the last row */
    float distance; /* 0xB0 */
} Parent;

extern Task *g_task_current;
extern Effect *g_task_current_work;
extern int g_task_paused;
extern Mtx g_view_matrix;
extern float math_floor(float angle);
extern float math_cos_turns(float angle);
extern int rand(void);
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
extern void math_mtx_mul(Mtx *target, Mtx *left, Mtx *right);

#define FIRST_STEP_RANGE 0.0333f
#define SECOND_STEP_RANGE 0.0721f
#define THIRD_STEP_RANGE 0.0135f
#define SECOND_SWAY 0.0322f
#define FIRST_SWAY 0.0333f

void boat_shadow_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    Task *owner = task->parent;
    Parent *parent = (Parent *)(owner + 1);
    Mtx matrix;
    float first, second, third, wave;

    if (parent->distance > 0) {
        first = work->phase0;
        second = work->phase1;
        third = work->phase2;
        if (!g_task_paused) {
            first += RANDOM(FIRST_STEP_RANGE);
            first -= math_floor(first);
            work->phase0 = first;
            second -= RANDOM(SECOND_STEP_RANGE);
            second -= math_floor(second);
            work->phase1 = second;
            third -= RANDOM(THIRD_STEP_RANGE);
            third -= math_floor(third);
            work->phase2 = third;
        }
        second = 1.0f + math_cos_turns(second) * SECOND_SWAY;
        first = 1.0f + math_cos_turns(first) * FIRST_SWAY;
        wave = math_cos_turns(third);
        work->red = work->green = work->blue = work->brightness * (1.0f + wave * 0.2f);
        matrix = parent->matrix;
        matrix.f[13] = task->pos.y + wave * 0.07f + 0.8f;
        matrix.f[0] *= first;
        matrix.f[1] *= first;
        matrix.f[2] *= first;
        matrix.f[8] *= second;
        matrix.f[9] *= second;
        matrix.f[10] *= second;
        math_mtx_mul(&matrix, &g_view_matrix, &matrix);
        ld_ext((float(*)[4]) & matrix);
        task->pos.x = parent->matrix.f[12];
        task->pos.y = parent->matrix.f[13];
        task->pos.z = parent->matrix.f[14];
        task->id = 4;
    } else
        task->id = 0;
}
