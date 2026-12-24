/* @unit 8c074fe0-8c075320 -round=zero -speed */
/* Creates the small lava bubbles. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;
    int unk_30, unk_34, sway_angle_a, sway_angle_b;
} Task;
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern float rand_lfsr_unit(void);
extern int rand(void);

typedef struct {
    int word[8];
} Block;
typedef struct {
    Vec4 x, y, z, at;
} Place;
typedef struct {
    char unk_00[40];
    float ground[2];
} Table;
typedef struct {
    int unk_00[3];
    int image; /* 0x0C */
    int ta0, ta1, ta2, ta3; /* 0x10 */
    int unk_20[4];
    Place place; /* 0x30 */
    Table *table; /* 0x70 */
    int angle; /* 0x74 */
} Shower;
typedef struct {
    int unk_00[8];
    float sx, sy, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    short frame;
    Block *draw; /* 0x3C */
    int image;
    int unk_44[8];
    float *ground, time, rate, sway; /* 0x64 */
} Drop;
extern Task *g_task_current;
extern Shower *g_task_current_work;
extern int *g_task_sq_ptr;
extern int g_task_paused, g_task_prewarming;
extern float g_stage_effect_depth, g_camera_sway_pitch;
extern char k_task_name_lava_small_bubble[], g_ground_view_matrix[], g_vec4_origin[];
extern void lava_small_bubble_update(void);
extern int rand_lfsr(void);
extern float math_sin_angle16(int);
extern void math_mtx_rot_zyx(void *, float, float, float), render_set_ground_matrix(void *);
extern int math_load_matrix_and_translate(char *, char *);

#define RING_RADIUS_SQ 484.0f /* 22 squared */
#define X_OFFSET (-100.0f)
#define X_RANGE 200.0f
#define Z_RANGE 0.0061037019f
#define Z_OFFSET (-100.0f)
#define SIZE_RANGE 0.0076296274f
#define SIZE_LEAST 600.0f
#define WIDTH_SCALE 0.615f
#define HEIGHT_RANGE 0.1f
#define HEIGHT_LEAST 0.9f
#define HEIGHT_SCALE 0.001f
#define DEPTH_FACTOR 1.1f
#define ANGLE_STEP_LEAST 50
#define PITCH_SWAY 0.0081f
#define ROLL_SWAY 0.00165f
#define YAW_SWAY 0.001f

/* Lava bubbles rising around the middle of the stage; the whole of it sways. */
void lava_bubble_spawner_update(void)
{
    Task *task = g_task_current;
    Place *place;
    float pitch, roll, yaw;
    Shower *shower = g_task_current_work;
    Task *self = task;
    if (!g_task_paused) {
        Task *bubble = task_create(SC_TASK_KIND_SPRITE, 1, lava_small_bubble_update,
                                   k_task_name_lava_small_bubble);
        if (bubble) {
            Drop *drop = (Drop *)(bubble + 1);
            float x, z, size;
            for (;;) {
                x = X_OFFSET + rand_lfsr_unit() * X_RANGE;
                z = (rand() & SC_RAND_MAX) * Z_RANGE + Z_OFFSET;
                if (!(x * x + z * z < RING_RADIUS_SQ))
                    break;
            }
            bubble->x = x;
            bubble->z = z;
            bubble->w = 1.0f;
            drop->ground = shower->table->ground;
            drop->time = 0.0f;
            drop->rate = rand_lfsr_unit() * 0.15f + 0.425f;
            size = (rand() & SC_RAND_MAX) * SIZE_RANGE + SIZE_LEAST;
            drop->sx = size * WIDTH_SCALE;
            drop->sy = size * (rand_lfsr_unit() * HEIGHT_RANGE + HEIGHT_LEAST) * HEIGHT_SCALE;
            drop->stretch_y = 1.0f;
            drop->stretch_x = 1.0f;
            drop->depth_scale = g_stage_effect_depth * DEPTH_FACTOR;
            drop->kind = 2;
            drop->reload_view = 0;
            drop->on_ground = 0;
            drop->turn = rand_lfsr() & 1;
            drop->wide_uvs = 0;
            drop->frame = 0;
            drop->draw = 0;
            drop->image = shower->image;
            drop->sway = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
        }
    }
    place = &shower->place;
    if (!g_task_paused) {
        task->sway_angle_a += rand_lfsr() & SC_ROLL_8;
        task->sway_angle_b += rand_lfsr() & SC_ROLL_128;
        shower->angle += (rand() & SC_ROLL_8) + ANGLE_STEP_LEAST;
    }
    place->at.z = place->at.x = 0.0f;
    place->at.y = math_sin_angle16(shower->angle) * 0.6f + 0.49999995f;
    pitch = math_sin_angle16(task->sway_angle_b) * PITCH_SWAY;
    roll = math_sin_angle16(self->sway_angle_a) * ROLL_SWAY;
    {
        int phase = task->sway_angle_b;
        phase -= task->sway_angle_a;
        yaw = math_sin_angle16(phase) * YAW_SWAY;
    }
    math_mtx_rot_zyx(place, pitch, yaw, roll);
    render_set_ground_matrix(place);
    g_camera_sway_pitch = -(pitch * 0.68f);
    math_load_matrix_and_translate(g_ground_view_matrix, g_vec4_origin);
    if (!g_task_prewarming) {
        int *from = &shower->ta0;
        int *out = g_task_sq_ptr;
        out[0] = from[0];
        out[1] = from[1];
        out[2] = from[2];
        out[3] = from[3];
        out[4] = 0xccffffff;
        out[5] = 0xff372214;
        prefetch(out);
        out += 8;
        g_task_sq_ptr = out;
    }
}
