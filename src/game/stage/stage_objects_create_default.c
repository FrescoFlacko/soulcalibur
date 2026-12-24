/* @unit 8c06ad20-8c06aea0 -round=zero -speed */
/* Creates a stage's animated objects with the default settings. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char unk_00[14];
    short rx, ry, rz;
    Vec3 pos;
} Place;
typedef struct {
    int index;
    float unk_04;
    float m[16];
    Place *place;
    int unk_4C, unk_50;
    Vec3 rot;
    float vx, vy, vz;
    int unk_6C, unk_70;
    float phase;
} Leaf;
typedef struct {
    char unk_00[32];
    Vec4 pos;
    char unk_30[16];
    Leaf leaf;
} Task;
extern short g_stage_object_count;
extern char k_task_name_stage_object_bob_sway[];
extern int task_reserve_model_list(int, int);
extern Task *task_create(int, int, void (*)(void), void *);
extern Place *stage_get_texture(int);
extern void math_mtx_rot_zyx(float *, float, float, float);
extern float rand_lfsr_unit(void);
extern int rand(void);
extern void stage_object_bob_sway(void);

#define ROT_X_SCALE (1.0f / 65536.0f)
#define ROT_Y_SCALE (1.0f / 65536.0f)
#define ROT_Z_SCALE (1.0f / 65536.0f)

int stage_objects_create_default(int arg)
{
    int i, r;
    int n = g_stage_object_count;
    r = task_reserve_model_list(n, arg);
    for (i = 0; i < n; i++) {
        Task *task = task_create(SC_TASK_KIND_MODEL, 1, stage_object_bob_sway,
                                 k_task_name_stage_object_bob_sway);
        Leaf *l = &task->leaf;
        Place *p = stage_get_texture(i);
        l->place = p;
        l->index = i;
        l->unk_04 = 0.3f;
        l->rot.x = (float)p->rx * (ROT_X_SCALE);
        l->rot.y = (float)p->ry * (ROT_Y_SCALE);
        l->rot.z = (float)p->rz * (ROT_Z_SCALE);
        task->pos.x = p->pos.x;
        task->pos.y = p->pos.y;
        task->pos.z = p->pos.z;
        task->pos.w = 1.0f;
        math_mtx_rot_zyx(l->m, l->rot.x, l->rot.y, l->rot.z);
        l->m[12] = task->pos.x;
        l->m[13] = task->pos.y;
        l->m[14] = task->pos.z;
        l->phase = (float)(rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
        l->vx = rand_lfsr_unit();
        l->vy = rand_lfsr_unit();
        l->vz = (float)(rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
    }
    return r;
}
