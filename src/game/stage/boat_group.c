/* @unit 8c082980-8c0836a0 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct { float f[16]; } Mtx;
typedef struct { int unk_000[44]; float view_depth; } Shade;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, unk_10, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;                               /* 0x20 */
    int unk_30[4];
    Shade work[1];
} Task;
typedef struct { float xx, xy, xz, xw, yx, yy, yz, yw, zx, zy, zz, zw; } Place;
typedef struct Effect {
    int slot, unk_004;
    struct { float m[12]; } place;          /* 0x08 */
    Vec3 at;                                /* 0x38 */
    int unk_044[4];
    float rot_x, rot_y, rot_z;
    float turn0, turn1, turn2;
    int unk_06C[2];
    float bob, sway;                        /* 0x74 */
    int unk_07C;
    float speed;                            /* 0x80 */
    Vec3 from;                              /* 0x84 */
} Effect;
typedef struct {
    int unk_000[2];
    Place place;                    /* 0x08 */
    Vec3 at;                            /* 0x38 */
    int unk_044[5];
    float unk_058, unk_05C;             /* 0x54 */
    float turn0, turn1, turn2;
    int unk_06C;
    Mtx world;                          /* 0x70 */
    float shade;                        /* 0xB0 */
} Reflection;
typedef struct {
    int unk_000[2];
    Mtx place;                          /* 0x08 */
    int unk_048[3];
    float rot_x, rot_y, rot_z;
    float turn0, turn1, turn2;
    int unk_06C[17];
    float shade;                        /* 0xB0 */
} Reflected;

extern Task *g_task_current;
extern Effect *g_task_current_work;
extern int g_stage_variant_index;
extern char k_task_name_boat_reflection[], g_view_matrix[], g_vec4_origin[];
extern float rand_lfsr_unit(void);
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern void math_mtx_rot_zyx_inverse(void *matrix, float x, float y, float z);
extern void math_load_matrix_and_translate(void *work, void *data);
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern void task_destroy(Task *task, int how);
extern int rand(void);
extern void boat_reflection_update(void);

/* Shades the thing by its depth in the light's view; the callers hand over
   more than it reads. */
void boat_compute_view_depth(Task *task, Vec3 *at, float size)
{
    Vec4 seen;
    Shade *work = task->work;

    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
    ftrv((float *)&task->pos, (float *)&seen);
    work->view_depth = seen.z;
}

void boat_group_task(void)
{
    Task *task = g_task_current;

    task->unk_12 = 0x7FFF;
    task->unk_14 = 1;
}

/* Lets the thing bob and turn about its place. */
void boat_anchored_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    float k = work->speed * 0.315f + 1.0f;

    work->bob += rand_lfsr_unit() * k * 0.01f + 0.003f;
    work->turn0 += rand_lfsr_unit() * k * 0.001f + 0.0005f;
    work->turn2 -= rand_lfsr_unit() * k * 0.002f + 0.001f;
    work->at.x = task->pos.x + work->from.x;
    work->at.z = task->pos.z + work->from.z;
    work->at.y = task->pos.y + work->from.y + math_sin_turns(work->bob) * 0.15f + -0.4f;
    work->turn1 += rand_lfsr_unit() * 0.001f + 0.001f;
    math_mtx_rot_zyx_inverse(&work->place, work->rot_x + math_sin_turns(work->turn0) * 0.0045f, work->rot_y + math_sin_turns(work->turn1) * 0.003f,
        work->rot_z + math_sin_turns(work->turn2) * 0.0053f);
    work->bob -= math_floor(work->bob);
    work->turn0 -= math_floor(work->turn0);
    work->turn1 -= math_floor(work->turn1);
    work->turn2 -= math_floor(work->turn2);
    boat_compute_view_depth(task, &work->at, 0.6f);
}

/* The same while it drifts to and fro the way it faces. */
void boat_drifting_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    Vec4 way;
    float s;

    work->sway -= rand_lfsr_unit() * 0.007f + 0.003f;
    work->bob += rand_lfsr_unit() * 0.007f + 0.003f;
    work->turn0 += rand_lfsr_unit() * 0.0015f + 0.001f;
    work->turn2 -= rand_lfsr_unit() * 0.002f + 0.002f;
    work->at.x = task->pos.x;
    work->at.z = task->pos.z;
    work->at.y = task->pos.y + math_sin_turns(work->bob) * 0.15f + -0.9f;
    work->turn1 += rand_lfsr_unit() * 0.003f + 0.002f;
    math_mtx_rot_zyx_inverse(&work->place, work->rot_x + math_sin_turns(work->turn0) * 0.004f, work->rot_y + math_sin_turns(work->turn1) * 0.003f,
        work->rot_z + math_sin_turns(work->turn2) * 0.0083f);
    way.x = 0.0f;
    way.y = 0.0f;
    way.z = 1.0f;
    way.w = 0.0f;
    ld_ext((void *)&work->place);
    ftrv((float *)&way, (float *)&way);
    s = math_sin_turns(work->sway) * 0.01f;
    task->pos.x += way.x * s;
    task->pos.z += way.z * s;
    work->at.x = task->pos.x;
    work->at.z = task->pos.z;
    work->bob -= math_floor(work->bob);
    work->sway -= math_floor(work->sway);
    work->turn0 -= math_floor(work->turn0);
    work->turn1 -= math_floor(work->turn1);
    work->turn2 -= math_floor(work->turn2);
    boat_compute_view_depth(task, &work->at, 0.6f);
}

/* As boat_anchored_update does, but fainter and at a fixed speed. */
void boat_anchored_calm_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;

    work->bob += rand_lfsr_unit() * 0.0047f + 0.0011f;
    work->turn0 += rand_lfsr_unit() * 0.0007f + 0.00037f;
    work->turn2 -= rand_lfsr_unit() * 0.0011f + 0.00049f;
    work->at.y = task->pos.y + math_sin_turns(work->bob) * 0.073f + -0.19f;
    work->turn1 += rand_lfsr_unit() * 0.001f + 0.001f;
    math_mtx_rot_zyx_inverse(&work->place, work->rot_x + math_sin_turns(work->turn0) * 0.00225f, work->rot_y + math_sin_turns(work->turn1) * 0.0015f,
        work->rot_z + math_sin_turns(work->turn2) * 0.00265f);
    work->bob -= math_floor(work->bob);
    work->turn0 -= math_floor(work->turn0);
    work->turn1 -= math_floor(work->turn1);
    work->turn2 -= math_floor(work->turn2);
    boat_compute_view_depth(task, &work->at, 0.6f);
}

/* As boat_drifting_update does, but fainter and without following the task. */
void boat_drifting_calm_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    Vec4 way;
    float s;

    work->sway -= rand_lfsr_unit() * 0.0031f + 0.0015f;
    work->bob += rand_lfsr_unit() * 0.0033f + 0.0013f;
    work->turn0 += rand_lfsr_unit() * 0.00073f + 0.0005f;
    work->turn2 -= rand_lfsr_unit() * 0.00097f + 0.0011f;
    work->at.y = task->pos.y + math_sin_turns(work->bob) * 0.073f + -0.447f;
    work->turn1 += rand_lfsr_unit() * 0.003f + 0.002f;
    math_mtx_rot_zyx_inverse(&work->place, work->rot_x + math_sin_turns(work->turn0) * 0.0019f, work->rot_y + math_sin_turns(work->turn1) * 0.00149f,
        work->rot_z + math_sin_turns(work->turn2) * 0.00415f);
    way.x = 0.0f;
    way.y = 0.0f;
    way.z = 1.0f;
    way.w = 0.0f;
    ld_ext((void *)&work->place);
    ftrv((float *)&way, (float *)&way);
    s = math_sin_turns(work->sway) * 0.01f;
    task->pos.x += way.x * s;
    task->pos.z += way.z * s;
    work->at.x = task->pos.x;
    work->at.z = task->pos.z;
    work->bob -= math_floor(work->bob);
    work->sway -= math_floor(work->sway);
    work->turn0 -= math_floor(work->turn0);
    work->turn1 -= math_floor(work->turn1);
    work->turn2 -= math_floor(work->turn2);
    boat_compute_view_depth(task, &work->at, 0.6f);
}

/* Tells the parent which task fills the slot. */
void boat_register_with_group(Task *task)
{
    int *slot = (int *)task->work;
    register Task **made = (Task **)task->parent->work;

    made[*slot] = task;
}

/* A reflection below its parent that breathes on three slow waves. */
void boat_reflection_update(void)
{
    Task *task = g_task_current;
    Reflection *work = (Reflection *)g_task_current_work;
    Task *parent = task->parent;
    Reflected *base = (Reflected *)parent->work;
    float a, sx, sy, sz;

    a = work->turn0;
    a += rand_lfsr_unit() * 0.0713f;
    a -= math_floor(a);
    work->turn0 = a;
    sx = math_sin_turns(a) * 0.0195f + 0.93f;
    work->shade = base->shade;
    a = work->turn1;
    a -= -(rand_lfsr_unit() * 0.0877f);
    a -= math_floor(a);
    work->turn1 = a;
    sz = math_sin_turns(a) * 0.0123f + 0.97f;
    a = work->turn2;
    a -= -(rand_lfsr_unit() * 0.0393f);
    a -= math_floor(a);
    work->turn2 = a;
    sy = math_sin_turns(a) * 0.0273f + 0.97f;
    sx *= sz;
    math_mtx_rot_zyx_inverse((Mtx *)&work->place,
        base->rot_x - math_sin_turns(base->turn0) * 0.004f,
        base->rot_y - math_sin_turns(base->turn1) * 0.003f,
        base->rot_z - math_sin_turns(base->turn2) * 0.0083f + 0.5f);
    work->at.x = base->place.f[12];
    work->at.z = base->place.f[14];
    work->at.y = parent->pos.y - base->place.f[13] + parent->pos.y + -3.9f;
    work->world = *(Mtx *)&work->place;
    work->place.yx *= sx;
    work->place.yy *= sx;
    work->place.yz *= sx;
    work->place.xx *= sy;
    work->place.xy *= sy;
    work->place.xz *= sy;
    work->place.zx *= sz;
    work->place.zy *= sz;
    work->place.zz *= sz;
    task->unk_10 = parent->unk_10;
}

/* Starts the still one in slot 5, with its reflection. */
void boat_anchored_init(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    Task *made;
    Effect *copy;

    work->turn0 = work->rot_x;
    work->turn2 = work->rot_z;
    work->rot_x = 0.005f;
    work->rot_z = 0.0f;
    task->run = !g_stage_variant_index ? boat_anchored_update : boat_anchored_calm_update;
    boat_register_with_group(task);
    made = task_create(6, 1, boat_reflection_update, k_task_name_boat_reflection);
    copy = (Effect *)made->work;
    *copy = *work;
    copy->slot = 5;
    copy->bob = (rand() & 0x7FFF) * 0.00003051851f;
    copy->sway = (rand() & 0x7FFF) * 0.00003051851f;
    task->run();
}

/* Starts the drifting one in slot 6, with its reflection. */
void boat_drifting_init(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    Task *made;
    Effect *copy;

    work->turn0 = work->rot_x;
    work->turn2 = work->rot_z;
    work->rot_x = 0.005f;
    work->rot_z = 0.0f;
    task->run = !g_stage_variant_index ? boat_drifting_update : boat_drifting_calm_update;
    boat_register_with_group(task);
    made = task_create(6, 1, boat_reflection_update, k_task_name_boat_reflection);
    copy = (Effect *)made->work;
    *copy = *work;
    copy->slot = 6;
    copy->bob = (rand() & 0x7FFF) * 0.00003051851f;
    copy->sway = (rand() & 0x7FFF) * 0.00003051851f;
    task->run();
}

/* Tells the parent, then ends the task. */
void boat_place_marker_init(void)
{
    Task *task = g_task_current;

    boat_register_with_group(task);
    task_destroy(task, 0);
}
