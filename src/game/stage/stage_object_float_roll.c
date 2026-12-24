/* @unit 8c06b1c0-8c06b380 -round=zero -speed */
/* Stage object that bobs and rolls on the water. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char unk_00[32];
    Vec3 pos;
    char unk_2C[12];
    int state;
} Task;
typedef struct {
    int unk_00, unk_04;
    float m[16];
    int unk_48, unk_4C, unk_50;
    Vec3 rot, rot0;
    int unk_6C;
    Vec3 pos0;
    int unk_7C;
    float p0, p1, p2, p3;
} Sway;
extern Task *g_task_current;
extern Sway *g_task_current_work;
extern int rand(void);
extern float rand_lfsr_unit(void), rand_lcg_unit(void), math_floor(float), math_sin_turns(float);
extern void math_mtx_rot_zyx(float *, float, float, float);

#define ROT_X_SWAY 0.00277777761221f
#define POS_Y_SWAY 0.18f

/* Bobs and rolls the object on two pairs of waves. */
void stage_object_float_roll(void)
{
    Task *task = g_task_current;
    Sway *sway = g_task_current_work;
    float a, b;
    if (!task->state) {
        sway->rot0.x = sway->rot.x;
        sway->rot0.y = sway->rot.y;
        sway->rot0.z = sway->rot.z;
        sway->pos0.x = task->pos.x;
        sway->pos0.y = task->pos.y;
        sway->pos0.z = task->pos.z;
        sway->p0 = rand_lfsr_unit();
        sway->p1 = (float)(rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
        sway->p2 = (float)(rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
        sway->p3 = rand_lfsr_unit();
        task->state++;
    }
    a = sway->p0;
    a -= rand_lcg_unit() * 0.00511f;
    a -= math_floor(a);
    sway->p0 = a;
    b = sway->p1;
    b += rand_lcg_unit() * 0.002236068f;
    b -= math_floor(b);
    sway->p1 = b;
    sway->rot.x = sway->rot0.x + (math_sin_turns(a) + math_sin_turns(b)) * ROT_X_SWAY;
    a = sway->p2;
    a += rand_lcg_unit() * 0.007890123f;
    a -= math_floor(a);
    sway->p2 = a;
    b = sway->p3;
    b -= rand_lcg_unit() * 0.00141421344597f;
    b -= math_floor(b);
    sway->p3 = b;
    task->pos.y = sway->pos0.y + (math_sin_turns(a) + math_sin_turns(b)) * POS_Y_SWAY;
    math_mtx_rot_zyx(sway->m, sway->rot.x, sway->rot.y, sway->rot.z);
    sway->m[13] = task->pos.y;
}
