/* @unit 8c082980-8c0836a0 -round=zero -speed */
/* Boats around Takamatsu Castle: how they bob, drift and mirror in the water. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    float f[16];
} Mtx;
typedef struct {
    int unk_000[44];
    float view_depth;
} Shade;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, unk_10, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos; /* 0x20 */
    int unk_30[4];
    Shade work[1];
} Task;
typedef struct {
    float xx, xy, xz, xw, yx, yy, yz, yw, zx, zy, zz, zw;
} Place;
typedef struct Effect {
    int slot, unk_004;
    struct {
        float m[12];
    } place; /* 0x08 */
    Vec3 at; /* 0x38 */
    int unk_044[4];
    float rot_x, rot_y, rot_z;
    float turn0, turn1, turn2;
    int unk_06C[2];
    float bob, sway; /* 0x74 */
    int unk_07C;
    float speed; /* 0x80 */
    Vec3 from; /* 0x84 */
} Effect;
typedef struct {
    int unk_000[2];
    Place place; /* 0x08 */
    Vec3 at; /* 0x38 */
    int unk_044[5];
    float unk_058, unk_05C; /* 0x54 */
    float turn0, turn1, turn2;
    int unk_06C;
    Mtx world; /* 0x70 */
    float shade; /* 0xB0 */
} Reflection;
typedef struct {
    int unk_000[2];
    Mtx place; /* 0x08 */
    int unk_048[3];
    float rot_x, rot_y, rot_z;
    float turn0, turn1, turn2;
    int unk_06C[17];
    float shade; /* 0xB0 */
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

#define BOAT_ANCHORED_BOB_STEP_RANGE 0.01f
#define BOAT_ANCHORED_BOB_STEP_LEAST 0.003f
#define BOAT_ANCHORED_TURN0_STEP_RANGE 0.001f
#define BOAT_ANCHORED_TURN0_STEP_LEAST 0.0005f
#define BOAT_ANCHORED_TURN2_STEP_RANGE 0.002f
#define BOAT_ANCHORED_TURN2_STEP_LEAST 0.001f
#define BOAT_ANCHORED_BOB_SWAY 0.15f
#define BOAT_ANCHORED_TURN1_STEP_RANGE 0.001f
#define BOAT_ANCHORED_TURN1_STEP_LEAST 0.001f
#define BOAT_ANCHORED_TURN0_SWAY 0.0045f
#define BOAT_ANCHORED_TURN1_SWAY 0.003f
#define BOAT_ANCHORED_TURN2_SWAY 0.0053f
#define BOAT_VIEW_SIZE 0.6f

/* Lets the thing bob and turn about its place. */
void boat_anchored_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    float k = work->speed * 0.315f + 1.0f;

    work->bob += rand_lfsr_unit() * k * BOAT_ANCHORED_BOB_STEP_RANGE + BOAT_ANCHORED_BOB_STEP_LEAST;
    work->turn0 +=
        rand_lfsr_unit() * k * BOAT_ANCHORED_TURN0_STEP_RANGE + BOAT_ANCHORED_TURN0_STEP_LEAST;
    work->turn2 -=
        rand_lfsr_unit() * k * BOAT_ANCHORED_TURN2_STEP_RANGE + BOAT_ANCHORED_TURN2_STEP_LEAST;
    work->at.x = task->pos.x + work->from.x;
    work->at.z = task->pos.z + work->from.z;
    work->at.y =
        task->pos.y + work->from.y + math_sin_turns(work->bob) * BOAT_ANCHORED_BOB_SWAY + -0.4f;
    work->turn1 +=
        rand_lfsr_unit() * BOAT_ANCHORED_TURN1_STEP_RANGE + BOAT_ANCHORED_TURN1_STEP_LEAST;
    math_mtx_rot_zyx_inverse(&work->place,
                             work->rot_x + math_sin_turns(work->turn0) * BOAT_ANCHORED_TURN0_SWAY,
                             work->rot_y + math_sin_turns(work->turn1) * BOAT_ANCHORED_TURN1_SWAY,
                             work->rot_z + math_sin_turns(work->turn2) * BOAT_ANCHORED_TURN2_SWAY);
    work->bob -= math_floor(work->bob);
    work->turn0 -= math_floor(work->turn0);
    work->turn1 -= math_floor(work->turn1);
    work->turn2 -= math_floor(work->turn2);
    boat_compute_view_depth(task, &work->at, BOAT_VIEW_SIZE);
}

#define BOAT_DRIFTING_SWAY_STEP_RANGE 0.007f
#define BOAT_DRIFTING_SWAY_STEP_LEAST 0.003f
#define BOAT_DRIFTING_BOB_STEP_RANGE 0.007f
#define BOAT_DRIFTING_BOB_STEP_LEAST 0.003f
#define BOAT_DRIFTING_TURN0_STEP_RANGE 0.0015f
#define BOAT_DRIFTING_TURN0_STEP_LEAST 0.001f
#define BOAT_DRIFTING_TURN2_STEP_RANGE 0.002f
#define BOAT_DRIFTING_TURN2_STEP_LEAST 0.002f
#define BOAT_DRIFTING_BOB_SWAY 0.15f
#define BOAT_DRIFTING_TURN1_STEP_RANGE 0.003f
#define BOAT_DRIFTING_TURN1_STEP_LEAST 0.002f
#define BOAT_DRIFTING_TURN0_SWAY 0.004f
#define BOAT_DRIFTING_TURN1_SWAY 0.003f
#define BOAT_DRIFTING_TURN2_SWAY 0.0083f
#define SWAY_SIZE 0.01f

/* The same while it drifts to and fro the way it faces. */
void boat_drifting_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    Vec4 way;
    float s;

    work->sway -= rand_lfsr_unit() * BOAT_DRIFTING_SWAY_STEP_RANGE + BOAT_DRIFTING_SWAY_STEP_LEAST;
    work->bob += rand_lfsr_unit() * BOAT_DRIFTING_BOB_STEP_RANGE + BOAT_DRIFTING_BOB_STEP_LEAST;
    work->turn0 +=
        rand_lfsr_unit() * BOAT_DRIFTING_TURN0_STEP_RANGE + BOAT_DRIFTING_TURN0_STEP_LEAST;
    work->turn2 -=
        rand_lfsr_unit() * BOAT_DRIFTING_TURN2_STEP_RANGE + BOAT_DRIFTING_TURN2_STEP_LEAST;
    work->at.x = task->pos.x;
    work->at.z = task->pos.z;
    work->at.y = task->pos.y + math_sin_turns(work->bob) * BOAT_DRIFTING_BOB_SWAY + -0.9f;
    work->turn1 +=
        rand_lfsr_unit() * BOAT_DRIFTING_TURN1_STEP_RANGE + BOAT_DRIFTING_TURN1_STEP_LEAST;
    math_mtx_rot_zyx_inverse(&work->place,
                             work->rot_x + math_sin_turns(work->turn0) * BOAT_DRIFTING_TURN0_SWAY,
                             work->rot_y + math_sin_turns(work->turn1) * BOAT_DRIFTING_TURN1_SWAY,
                             work->rot_z + math_sin_turns(work->turn2) * BOAT_DRIFTING_TURN2_SWAY);
    way.x = 0.0f;
    way.y = 0.0f;
    way.z = 1.0f;
    way.w = 0.0f;
    ld_ext((void *)&work->place);
    ftrv((float *)&way, (float *)&way);
    s = math_sin_turns(work->sway) * SWAY_SIZE;
    task->pos.x += way.x * s;
    task->pos.z += way.z * s;
    work->at.x = task->pos.x;
    work->at.z = task->pos.z;
    work->bob -= math_floor(work->bob);
    work->sway -= math_floor(work->sway);
    work->turn0 -= math_floor(work->turn0);
    work->turn1 -= math_floor(work->turn1);
    work->turn2 -= math_floor(work->turn2);
    boat_compute_view_depth(task, &work->at, BOAT_VIEW_SIZE);
}

#define BOAT_ANCHORED_CALM_BOB_STEP_RANGE 0.0047f
#define BOAT_ANCHORED_CALM_BOB_STEP_LEAST 0.0011f
#define BOAT_ANCHORED_CALM_TURN0_STEP_RANGE 0.0007f
#define BOAT_ANCHORED_CALM_TURN0_STEP_LEAST 0.00037f
#define BOAT_ANCHORED_CALM_TURN2_STEP_RANGE 0.0011f
#define BOAT_ANCHORED_CALM_TURN2_STEP_LEAST 0.00049f
#define BOAT_ANCHORED_CALM_BOB_SWAY 0.073f
#define BOAT_ANCHORED_CALM_TURN1_STEP_RANGE 0.001f
#define BOAT_ANCHORED_CALM_TURN1_STEP_LEAST 0.001f
#define BOAT_ANCHORED_CALM_TURN0_SWAY 0.00225f
#define BOAT_ANCHORED_CALM_TURN1_SWAY 0.0015f
#define BOAT_ANCHORED_CALM_TURN2_SWAY 0.00265f

/* As boat_anchored_update does, but fainter and at a fixed speed. */
void boat_anchored_calm_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;

    work->bob +=
        rand_lfsr_unit() * BOAT_ANCHORED_CALM_BOB_STEP_RANGE + BOAT_ANCHORED_CALM_BOB_STEP_LEAST;
    work->turn0 += rand_lfsr_unit() * BOAT_ANCHORED_CALM_TURN0_STEP_RANGE +
                   BOAT_ANCHORED_CALM_TURN0_STEP_LEAST;
    work->turn2 -= rand_lfsr_unit() * BOAT_ANCHORED_CALM_TURN2_STEP_RANGE +
                   BOAT_ANCHORED_CALM_TURN2_STEP_LEAST;
    work->at.y = task->pos.y + math_sin_turns(work->bob) * BOAT_ANCHORED_CALM_BOB_SWAY + -0.19f;
    work->turn1 += rand_lfsr_unit() * BOAT_ANCHORED_CALM_TURN1_STEP_RANGE +
                   BOAT_ANCHORED_CALM_TURN1_STEP_LEAST;
    math_mtx_rot_zyx_inverse(
        &work->place, work->rot_x + math_sin_turns(work->turn0) * BOAT_ANCHORED_CALM_TURN0_SWAY,
        work->rot_y + math_sin_turns(work->turn1) * BOAT_ANCHORED_CALM_TURN1_SWAY,
        work->rot_z + math_sin_turns(work->turn2) * BOAT_ANCHORED_CALM_TURN2_SWAY);
    work->bob -= math_floor(work->bob);
    work->turn0 -= math_floor(work->turn0);
    work->turn1 -= math_floor(work->turn1);
    work->turn2 -= math_floor(work->turn2);
    boat_compute_view_depth(task, &work->at, BOAT_VIEW_SIZE);
}

#define BOAT_DRIFTING_CALM_SWAY_STEP_RANGE 0.0031f
#define BOAT_DRIFTING_CALM_SWAY_STEP_LEAST 0.0015f
#define BOAT_DRIFTING_CALM_BOB_STEP_RANGE 0.0033f
#define BOAT_DRIFTING_CALM_BOB_STEP_LEAST 0.0013f
#define BOAT_DRIFTING_CALM_TURN0_STEP_RANGE 0.00073f
#define BOAT_DRIFTING_CALM_TURN0_STEP_LEAST 0.0005f
#define BOAT_DRIFTING_CALM_TURN2_STEP_RANGE 0.00097f
#define BOAT_DRIFTING_CALM_TURN2_STEP_LEAST 0.0011f
#define BOAT_DRIFTING_CALM_BOB_SWAY 0.073f
#define BOAT_DRIFTING_CALM_TURN1_STEP_RANGE 0.003f
#define BOAT_DRIFTING_CALM_TURN1_STEP_LEAST 0.002f
#define BOAT_DRIFTING_CALM_TURN0_SWAY 0.0019f
#define BOAT_DRIFTING_CALM_TURN1_SWAY 0.00149f
#define BOAT_DRIFTING_CALM_TURN2_SWAY 0.00415f

/* As boat_drifting_update does, but fainter and without following the task. */
void boat_drifting_calm_update(void)
{
    Task *task = g_task_current;
    Effect *work = g_task_current_work;
    Vec4 way;
    float s;

    work->sway -=
        rand_lfsr_unit() * BOAT_DRIFTING_CALM_SWAY_STEP_RANGE + BOAT_DRIFTING_CALM_SWAY_STEP_LEAST;
    work->bob +=
        rand_lfsr_unit() * BOAT_DRIFTING_CALM_BOB_STEP_RANGE + BOAT_DRIFTING_CALM_BOB_STEP_LEAST;
    work->turn0 += rand_lfsr_unit() * BOAT_DRIFTING_CALM_TURN0_STEP_RANGE +
                   BOAT_DRIFTING_CALM_TURN0_STEP_LEAST;
    work->turn2 -= rand_lfsr_unit() * BOAT_DRIFTING_CALM_TURN2_STEP_RANGE +
                   BOAT_DRIFTING_CALM_TURN2_STEP_LEAST;
    work->at.y = task->pos.y + math_sin_turns(work->bob) * BOAT_DRIFTING_CALM_BOB_SWAY + -0.447f;
    work->turn1 += rand_lfsr_unit() * BOAT_DRIFTING_CALM_TURN1_STEP_RANGE +
                   BOAT_DRIFTING_CALM_TURN1_STEP_LEAST;
    math_mtx_rot_zyx_inverse(
        &work->place, work->rot_x + math_sin_turns(work->turn0) * BOAT_DRIFTING_CALM_TURN0_SWAY,
        work->rot_y + math_sin_turns(work->turn1) * BOAT_DRIFTING_CALM_TURN1_SWAY,
        work->rot_z + math_sin_turns(work->turn2) * BOAT_DRIFTING_CALM_TURN2_SWAY);
    way.x = 0.0f;
    way.y = 0.0f;
    way.z = 1.0f;
    way.w = 0.0f;
    ld_ext((void *)&work->place);
    ftrv((float *)&way, (float *)&way);
    s = math_sin_turns(work->sway) * SWAY_SIZE;
    task->pos.x += way.x * s;
    task->pos.z += way.z * s;
    work->at.x = task->pos.x;
    work->at.z = task->pos.z;
    work->bob -= math_floor(work->bob);
    work->sway -= math_floor(work->sway);
    work->turn0 -= math_floor(work->turn0);
    work->turn1 -= math_floor(work->turn1);
    work->turn2 -= math_floor(work->turn2);
    boat_compute_view_depth(task, &work->at, BOAT_VIEW_SIZE);
}

/* Tells the parent which task fills the slot. */
void boat_register_with_group(Task *task)
{
    int *slot = (int *)task->work;
    register Task **made = (Task **)task->parent->work;

    made[*slot] = task;
}

#define WIDTH_SWAY 0.0195f
#define WIDTH_MIDDLE 0.93f
#define HEIGHT_SWAY 0.0273f
#define HEIGHT_MIDDLE 0.97f
#define BOAT_REFLECTION_TURN0_SWAY 0.004f
#define BOAT_REFLECTION_TURN1_SWAY 0.003f
#define BOAT_REFLECTION_TURN2_SWAY 0.0083f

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
    sx = math_sin_turns(a) * WIDTH_SWAY + WIDTH_MIDDLE;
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
    sy = math_sin_turns(a) * HEIGHT_SWAY + HEIGHT_MIDDLE;
    sx *= sz;
    math_mtx_rot_zyx_inverse(
        (Mtx *)&work->place, base->rot_x - math_sin_turns(base->turn0) * BOAT_REFLECTION_TURN0_SWAY,
        base->rot_y - math_sin_turns(base->turn1) * BOAT_REFLECTION_TURN1_SWAY,
        base->rot_z - math_sin_turns(base->turn2) * BOAT_REFLECTION_TURN2_SWAY + 0.5f);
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

#define BOAT_ANCHORED_SLOT 5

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
    made = task_create(SC_TASK_KIND_MODEL, 1, boat_reflection_update, k_task_name_boat_reflection);
    copy = (Effect *)made->work;
    *copy = *work;
    copy->slot = BOAT_ANCHORED_SLOT;
    copy->bob = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
    copy->sway = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
    task->run();
}

#define BOAT_DRIFTING_SLOT 6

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
    made = task_create(SC_TASK_KIND_MODEL, 1, boat_reflection_update, k_task_name_boat_reflection);
    copy = (Effect *)made->work;
    *copy = *work;
    copy->slot = BOAT_DRIFTING_SLOT;
    copy->bob = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
    copy->sway = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
    task->run();
}

/* Tells the parent, then ends the task. */
void boat_place_marker_init(void)
{
    Task *task = g_task_current;

    boat_register_with_group(task);
    task_destroy(task, 0);
}
