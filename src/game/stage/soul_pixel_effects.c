/* @unit 8c08ad80-8c08b1c0 -round=zero -speed */
/* The souls and soul particles of the Chaos stage. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

#define fabs(x) _builtin_fabsf(x)
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))

/* A soul blown around the stage. */
typedef struct {
    float f[4];
} Frame;
typedef struct {
    int unk_00[3];
    float size; /* 0x0C */
    float pitch, yaw, roll; /* 0x10 */
    void *packet; /* 0x1C */
    unsigned char unk_20, unk_21, unk_22, unk_23;
    void *shape, *corners, *normals, *uv; /* 0x24 */
    float uv_rect;
    int unk_38;
    float unk_3C;
    float unk_40, unk_44, unk_48;
    int unk_4C;
    int parameter[8]; /* 0x50 */
    Frame *frames; /* 0x70 */
    float time;
    int turning;
    float yaw_swing, base_yaw, yaw_phase;
    Vec3 speed; /* 0x88 */
} Leaf;

/* A streak drawn from where it started to where it is. */
typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    Vec3 speed;
    int unk_0C;
    Vec4 ends[2]; /* 0x10 */
    Vec4 screen[2]; /* 0x30, transformed */
    unsigned char blue, green, red, alpha; /* 0x50 */
} Streak;

extern Task *g_task_current;
extern void *g_task_current_work;
extern int g_task_paused;
extern float g_camera_yaw;
extern char g_view_matrix[], g_vec4_origin[];
extern int rand(void);
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern float math_get_last_cos(void);
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern void render_unpack_uv16(Frame *frame, float *out);
extern void math_load_matrix_and_translate(void *work, void *data);
extern void render_project_points(Vec4 *in, Vec4 *out, int count, float w);
extern void render_line_gradient(Vec4 *a, Vec4 *b, int color, int, unsigned int, int);
extern void task_destroy(Task *task, int mode);

#define TIME_LIMIT 0.249f
#define TIME_MOST 0.25f
#define ROLL_STEP 0.141421356f
#define TIME_STEP_LEAST 0.6f
#define TIME_STEP_RANGE 0.17f
#define FRAME_END 32
#define POS_X_STEP_SCALE 0.0987f
#define POS_Y_RANGE 4.8f
#define POS_Y_LEAST 0.1f

/*
 * Moves a soul: turns it towards the wind, spins it and wraps it around the
 * stage. The "if (0)" and "while (0)" statements emit nothing; the original's
 * register choice needs uses like them.
 */
void stage_soul_leaf_update(void)
{
    Task *task = g_task_current;
    float time;
    float turn;
    Leaf *work;
    int frame;
    float c;
    float sine, target;
    float size;
    float angle;

    work = (Leaf *)g_task_current_work;
    target = (angle = g_camera_yaw) - math_floor(angle);
    if (target < 0.0f)
        target += 1.0f;
    if (target > 0.5f)
        target -= 1.0f;
    if (0) /* SHC regalloc barrier */
        turn = size;
    angle = work->yaw;
    if (0.0f > angle)
        angle += 1.0f;
    if (angle > 0.5f)
        angle -= 1.0f;
    while (0) { /* SHC regalloc barrier */
        target = turn;
    }
    if (0 == work->turning) {
        size = fabs(target - angle);
        if (size > 0.5f) {
            turn = -fabs(target) - fabs(angle) + 1.0f;
            if (work->yaw < 0.0f)
                turn = -turn;
        } else
            turn = target - angle;
        if (RANDOM(1.0f) < turn * turn * 1.3f + 0.03f) {
            work->turning = 1;
            work->yaw_swing = turn;
            work->base_yaw = angle;
            work->yaw_phase = 0.0f;
        }
    } else {
        time = work->yaw_phase;
        if (TIME_LIMIT < time)
            work->turning = 0;
        work->yaw = work->yaw_swing * math_sin_turns(time) + work->base_yaw;
        time = 1.0f / 120.0f + time;
        if (TIME_MOST < time)
            time = TIME_MOST;
        work->yaw_phase = time;
    }
    work->roll -= ROLL_STEP;
    work->roll -= math_floor(work->roll);
    work->yaw -= math_floor(work->yaw);
    time = work->time;
    time += TIME_STEP_LEAST + RANDOM(TIME_STEP_RANGE);
    frame = time;
    if (frame >= FRAME_END) {
        frame %= 45;
        frame += 12;
        time -= math_floor(time);
        time += frame;
    }
    work->time = time;
    render_unpack_uv16(&work->frames[frame], &work->uv_rect);
    sine = math_sin_turns(work->yaw);
    c = math_get_last_cos();
    task->pos.x += sine * POS_X_STEP_SCALE;
    task->pos.z = c * 0.0987f + task->pos.z;
    while (0) { /* SHC regalloc barrier */
        angle = work->yaw;
    }
    if (17.5f < fabs(task->pos.x)) {
        if (task->pos.x < 0.0f)
            task->pos.x += 35.0f;
        else
            task->pos.x += -35.0f;
        task->pos.y = rand_lfsr_unit() * POS_Y_RANGE + POS_Y_LEAST;
    }
    if (fabs(task->pos.z) > 17.5f) {
        if (task->pos.z < 0.0f)
            task->pos.z = 35.0f + task->pos.z;
        else
            task->pos.z = -35.0f + task->pos.z;
        task->pos.y = POS_Y_RANGE * rand_lfsr_unit() + POS_Y_LEAST;
    }
}

void effect_soul_pixel_end_update(void)
{
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

#define SPEED_X_KEEP 0.998f
#define SPEED_Y_KEEP 0.998f
#define SPEED_Z_KEEP 0.998f
#define ALPHA_STEP 5

void effect_soul_pixel_update(void)
{
    Task *task = g_task_current;
    Streak *work = (Streak *)g_task_current_work;
    Vec4 unused; /* leaves its place on the stack */
    Vec4 *screen;
    int alpha;

    if (task->param == 0) {
        work->ends[0].x = task->pos.x;
        work->ends[0].y = task->pos.y;
        work->ends[0].z = task->pos.z;
        work->ends[0].w = 1.0f;
        work->ends[1].x = task->pos.x;
        work->ends[1].y = task->pos.y;
        work->ends[1].z = task->pos.z;
        work->ends[1].w = 1.0f;
        task->param = 1;
    }
    if (!g_task_paused) {
        work->ends[0].x += work->speed.x;
        work->ends[0].y += work->speed.y;
        work->ends[0].z += work->speed.z;
        work->speed.x *= SPEED_X_KEEP;
        work->speed.y *= SPEED_Y_KEEP;
        work->speed.z *= SPEED_Z_KEEP;
    }
    render_project_points(work->ends, work->screen, 2, 1.0f);
    screen = work->screen;
    if (screen[0].z > 0.0f && screen[1].z > 0.0f)
        render_line_gradient(&work->screen[0], &work->screen[1], *(int *)&work->blue, 0,
                             SC_PVR_BLEND_ADD, 2);
    if (!g_task_paused) {
        work->blue -= 5;
        work->green -= 2;
        alpha = work->alpha;
        alpha -= ALPHA_STEP;
        if (alpha <= 0)
            task_destroy(task, 0);
        work->alpha = alpha;
    }
}
