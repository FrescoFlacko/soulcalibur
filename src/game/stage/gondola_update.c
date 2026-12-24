/* @unit 8c086400-8c086920 -round=zero -speed */
/* The gondolas of the City of Water and their reflections. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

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
    int unk_044[4];
    float rot_x;
    float rot_y;
    float rot_z;
    int unk_060[5];
    float base_y;
    int unk_078;
    float base_rot_x;
    int unk_080;
    float base_rot_z;
    float phase0;
    float phase1;
    float phase2;
    float phase3;
    float phase4;
    float phase5;
} Drift;

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    Vec3 scale;
    int unk_00C[3];
    unsigned char red, green, blue, alpha; /* 0x18 */
    int unk_01C[14];
    float unk_054, unk_058;
    int unk_05C[6];
    float base_y;
    int unk_078[8];
    Vec4 *to, *from; /* 0x98 */
    float turn2, turn3, lift2, lift3, turn0; /* 0xA0 */
    float shine; /* 0xB4 */
} Effect;

extern Task *g_task_current;
extern Effect *g_task_current_work;
extern float rand_lfsr_unit(void);
extern float rand_lcg_unit(void);
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern float math_cos_turns(float angle);
extern void math_mtx_rot_yzx(Mtx *matrix, float x, float y, float z);
extern int rand(void);

#define COLOR_SWAY 10.0f
#define COLOR_BASE 85.0f

/* Follows its parent and lets three corners of its quad sway around the originals. */
void gondola_reflection_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    Task *parent = task->parent;
    Effect *base = (Effect *)(parent + 1);
    float a, sine, cosine;

    work->scale.x = -base->unk_054;
    work->scale.y = base->unk_058;
    work->scale.z = -base->unk_054;
    task->pos.y = base->base_y - parent->pos.y + base->base_y;

    a = work->turn2;
    a += rand_lcg_unit() * 0.03f + 0.01f;
    a -= math_floor(a);
    work->turn2 = a;
    fsca((int)(a * SC_ANGLE_UNITS_MAX), &sine, &cosine);
    work->to[2].x = work->from[2].x + sine * 0.1697056f;
    work->to[2].z = work->from[2].z + cosine * 0.25980762f;
    a = work->lift2;
    a -= (rand() & SC_RAND_MAX) * 6.1037014e-7f + 0.01f;
    a -= math_floor(a);
    work->lift2 = a;
    work->to[2].y = work->from[2].y + math_sin_turns(a) * 0.14814812f;

    a = work->turn3;
    a -= rand_lcg_unit() * 0.03f + 0.01f;
    a -= math_floor(a);
    work->turn3 = a;
    fsca((int)(a * SC_ANGLE_UNITS_MAX), &sine, &cosine);
    work->to[3].x = work->from[3].x + sine * 0.21213203f;
    work->to[3].z = work->from[3].z + cosine * 0.31176913f;
    a = work->lift3;
    a += (rand() & SC_RAND_MAX) * 6.1037014e-7f + 0.01f;
    a -= math_floor(a);
    work->lift3 = a;
    work->to[3].y = work->from[3].y + math_sin_turns(a) * 0.16666665f;

    a = work->turn0;
    a += (rand() & SC_RAND_MAX) * 6.1037014e-7f + 0.01f;
    a -= math_floor(a);
    work->turn0 = a;
    fsca((int)(a * SC_ANGLE_UNITS_MAX), &sine, &cosine);
    work->to[0].x = work->from[0].x + sine * 0.14142135f;
    work->to[0].z = work->from[0].z + cosine * 0.17320508f;

    cosine = work->shine;
    cosine += rand_lfsr_unit() * 0.02469f;
    cosine -= math_floor(cosine);
    work->shine = cosine;
    work->blue = work->green = work->red = math_cos_turns(cosine) * COLOR_SWAY + COLOR_BASE;
}

#define POS_Y_MIDDLE (-1.5f)
#define POS_Y_SWAY 0.14142135f
#define ROT_X_SWAY 0.0017320508f
#define FIRST_LEAST 0.001f
#define SECOND_LEAST 0.0003f
#define ROT_Z_SWAY 0.014142136f

/* Drifts slowly around its place, each axis on two waves. */
void gondola_update(void)
{
    Task *task = g_task_current;
    Drift *work = (Drift *)g_task_current_work;
    float first, second;

    first = work->phase0 + rand_lcg_unit() * 0.00823193f;
    first -= math_floor(first);
    work->phase0 = first;
    second = work->phase1 + rand_lcg_unit() * 0.0031231698f;
    second -= math_floor(second);
    work->phase1 = second;
    task->pos.y =
        work->base_y +
        (math_sin_turns(first) + math_sin_turns(second) * 0.5f + POS_Y_MIDDLE) * POS_Y_SWAY;
    second = work->phase2 + rand_lcg_unit() * 0.0046528294f;
    second -= math_floor(second);
    work->phase2 = second;
    first = work->phase3 + rand_lcg_unit() * 0.00176527f;
    first -= math_floor(first);
    work->phase3 = first;
    work->rot_x =
        work->base_rot_x + (math_sin_turns(second) + math_sin_turns(first) * 0.5f) * ROT_X_SWAY;
    first = work->phase4 + rand_lcg_unit() * 0.0025791f + FIRST_LEAST;
    first -= math_floor(first);
    work->phase4 = first;
    second = work->phase5 + rand_lcg_unit() * 0.0010079f + SECOND_LEAST;
    second -= math_floor(second);
    work->phase5 = second;
    work->rot_z =
        work->base_rot_z + (math_sin_turns(first) + math_sin_turns(second) * 0.5f) * ROT_Z_SWAY;
    math_mtx_rot_yzx((Mtx *)work->place, work->rot_x, work->rot_y, work->rot_z);
    work->x = task->pos.x;
    work->y = task->pos.y;
    work->z = task->pos.z;
}
