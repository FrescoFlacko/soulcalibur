/* @unit 8c07ea60-8c07f2e0 -round=zero -speed */
/* Creates the snow, and sets up Takamatsu Castle in winter. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    float m[4][4];
} Matrix;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos; /* 0x20 */
    int unk_30, unk_34, turn_counter, unk_3C;
} Task;
typedef struct {
    int unk_00[12];
    int format;
} Image;
typedef struct {
    Image *image;
    int second;
} Pair;
typedef struct {
    char unk_00[0x17afe0];
    char table[4];
} Game;
typedef struct {
    Pair skin;
    int least, spread, wait, missed; /* 0x08 */
    int always; /* 0x18 */
    int unk_1C;
    float chance, height; /* 0x20 */
    int unk_28[2];
    float low[2], high[2]; /* 0x30 */
    int uv0, uv1, uv2, uv3; /* 0x40 */
    int ta0, ta1, ta2, ta3, color, over; /* 0x50 */
} Source;
typedef struct {
    int unk_00[8];
    float width, height, sx, sy, sz; /* 0x20 */
    char mode, reload_view, on_ground;
    unsigned char turn; /* 0x34 */
    short wide_uvs, frame;
    int *look; /* 0x3C */
    int *uv; /* 0x40 */
    int unk_44[3];
    float dx, dy, dz; /* 0x50 */
    int unk_5C;
    unsigned color; /* 0x60 */
    float drift_phase_x, drift_phase_z;
} Drop;
typedef struct {
    char unk_000[52];
    float y;
    char unk_038[200];
} Part;
typedef struct {
    Part parts[5];
} Model;
typedef struct {
    char unk_0000[468];
    Matrix *model;
    char unk_01D8[17412];
} Player;
typedef struct {
    char unk_000[252];
    float view_pitch, view_yaw, view_roll;
    char unk_108[52];
    Vec3 at;
} View;
extern Task *g_task_current;
extern Source *g_task_current_work;
extern unsigned g_task_paused;
extern int g_system_paused;
extern Player g_fighter_models[];
extern View g_camera_state;
extern Vec3 g_wind_vector;
extern char k_task_name_snow_flake[], k_task_name_snow_spawner[];
extern char g_view_matrix[], g_vec4_origin[];
extern Game *g_work_ram;
extern int g_system_demo_kind; /* g_system.still */
extern int g_task_prewarming, g_task_run_count;
typedef struct {
    int unk_00[56];
    int demo_kind;
} Setup;
extern Setup g_system;
extern void math_load_matrix_and_translate(char *, char *);
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern void snow_flake_update(void);
extern int syTmrGenGetCount(void), rand(void);
extern int syTmrGetCount(void);
extern float rand_lfsr_unit(void), math_sin_turns(float), math_get_last_cos(void);
extern void math_mtx_rot_zyx(Matrix *, float, float, float);

#define SPAWN_HALF_TURN 0.111111112f /* 40 degrees */
#define SPAWN_TURN_RANGE 0.22222223f
#define SPAWN_SIDE_TURN_RANGE 0.7777778f
#define SPAWN_SIDE_HALF_TURN 0.3888889f
#define SPAWN_HEIGHT 7.0f
#define SPAWN_SIDE_HEIGHT 8.0f
#define SPAWN_AREA 10.0f
#define FOOT_MARGIN 0.4f
#define WIND_SHARE 0.018181818f
#define SPEED_NOISE 0.16f
#define FLAKE_COLOR 0x99999999
#define ENBU_WAIT 300
#define ENBU_CHANCE 0.65f
#define ENBU_FLAKES 495
#define STAGE_WAIT 180
#define STAGE_CHANCE 0.55f
#define STAGE_FLAKES 145
#define ENBU_SPAWNERS 6
#define ENBU_POOL 505
#define STAGE_POOL 155
#define LOW_STEP 0.15f
#define HIGH_STEP 0.15f
#define WAIT_STEP_DIVISOR 8
#define DIST_GROWTH 12.0f
#define TURN_STEP_SCALE 0.47f
#define TRIES 3
#define POS_X_RANGE 0.00073242188f
#define POS_X_OFFSET (-12.0f)
#define POS_Z_RANGE 0.00073242188f
#define POS_Z_OFFSET (-12.0f)
#define POS_Y_RANGE 0.00024414063f
#define WIDTH_MOST 14.759999f
#define WIDTH_RANGE 5.0f
#define TURN_COUNTER_SCALE 16
#define WAIT 3
#define HEIGHT_OFFSET 13.0f

/* Keeps snow falling around the two players. */
void snow_spawner_update(void)
{
    Drop *drop;
    Task *task = g_task_current;
    Source *source = g_task_current_work;
    int stop = g_task_paused | g_system_paused;
    int i;
    Vec3 *wind;
    Task *made;

    for (i = 0; i < 2; i++) {
        Matrix *m = g_fighter_models[i].model;
        float high = m[4].m[3][1] + FOOT_MARGIN;
        float low = m[16].m[3][1];
        if (high > low) {
            if (low > m[19].m[3][1])
                low = m[19].m[3][1];
            low -= LOW_STEP;
        } else {
            float swap = low;
            low = high;
            high = swap;
            if (m[19].m[3][1] > high)
                high = m[19].m[3][1];
            high += HIGH_STEP;
        }
        source->low[i] = low;
        source->high[i] = high;
    }
    i = source->wait;
    if (!stop && (source->wait = i - 1, i <= 0 || source->always)) {
        made =
            task_create(SC_TASK_KIND_SPRITE_FACING, 1, snow_flake_update, k_task_name_snow_flake);
        if (made) {
            drop = (Drop *)(made + 1);
            source->wait = (syTmrGenGetCount() & source->spread) + source->least;
            if (source->least)
                source->wait += task->children / WAIT_STEP_DIVISOR;
            source->missed = 0;
            if (!source->always) {
                Vec4 v;
                Matrix m;
                View *view = &g_camera_state;
                float dist, turn, sine, cosine;
                dist = rand_lfsr_unit();
                if (dist > source->chance) {
                    dist = rand_lfsr_unit();
                    turn = rand_lfsr_unit();
                    dist *= DIST_GROWTH;
                    turn *= SPAWN_TURN_RANGE;
                    turn -= SPAWN_HALF_TURN;
                    sine = math_sin_turns(turn);
                    cosine = math_get_last_cos();
                    v.x = dist * sine;
                    v.z = -(dist * cosine);
                    if (0.07777778f > fabsf(turn)) {
                        turn = rand_lfsr_unit() * 2.0f;
                        turn += dist * TURN_STEP_SCALE;
                        v.y = turn;
                    } else
                        v.y = 1.0f + rand_lfsr_unit() * SPAWN_HEIGHT;
                } else {
                    dist = rand_lfsr_unit();
                    turn = rand_lfsr_unit();
                    dist *= DIST_GROWTH;
                    turn *= SPAWN_SIDE_TURN_RANGE;
                    turn -= SPAWN_SIDE_HALF_TURN;
                    turn += 0.5f;
                    sine = math_sin_turns(turn);
                    cosine = math_get_last_cos();
                    v.x = dist * sine;
                    dist *= cosine;
                    v.z = -dist;
                    v.y = 1.0f + rand_lfsr_unit() * SPAWN_SIDE_HEIGHT;
                }
                v.w = 1.0f;
                math_mtx_rot_zyx(&m, view->view_pitch, view->view_yaw, view->view_roll);
                m.m[3][0] = view->at.x;
                m.m[3][1] = view->at.y;
                m.m[3][2] = view->at.z;
                ld_ext((void *)&m);
                ftrv((float *)&v, (float *)&made->pos);
            } else {
                int tries = TRIES;
                do {
                    made->pos.x = rand() * POS_X_RANGE + POS_X_OFFSET;
                    made->pos.z = POS_Z_RANGE * rand() + POS_Z_OFFSET;
                } while (SPAWN_AREA < fabsf(made->pos.x) ||
                         (fabsf(made->pos.z) > SPAWN_AREA && tries-- > 0));
                made->pos.y = rand() * POS_Y_RANGE + 1.0f;
                made->pos.w = 1.0f;
            }
            wind = &g_wind_vector;
            drop->dx = wind->x * WIND_SHARE + math_sin_turns(rand_lfsr_unit()) * SPEED_NOISE;
            drop->dy = (float)(unsigned)(((syTmrGetCount() & 63) + 9) * 16) * 0.001f;
            drop->dz = wind->z * WIND_SHARE +
                       math_sin_turns((rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT) * SPEED_NOISE;
            drop->width = drop->height = WIDTH_MOST - rand_lfsr_unit() * WIDTH_RANGE;
            drop->sy = 1.0f;
            drop->sx = 1.0f;
            drop->sz = 1.0f;
            drop->mode = 2;
            drop->reload_view = 0;
            drop->on_ground = 0;
            drop->turn = rand() & SC_ROLL_4;
            task->turn_counter = drop->turn * TURN_COUNTER_SCALE;
            drop->frame = 0;
            drop->look = &source->ta0;
            drop->uv = &source->uv0;
            drop->drift_phase_x = rand_lfsr_unit();
            drop->drift_phase_z = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
            drop->color = FLAKE_COLOR;
        } else {
            source->wait = WAIT;
            source->missed += 1;
        }
    }
    source->height = HEIGHT_OFFSET - source->missed * 0.5f;
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
    source->color = 0xcc6e7a8e;
}

extern int archive_get_entry(int file, int index);
extern void texture_load_pal4(int file, int first, int kind, Pair *image, char *table);
extern void wind_update_turning(void), task_run_all(void);

#define SKIN_BANK 19
#define PVR_TSP_WORD 0x8491a0d2
#define SNOW_COLOR 0xff6e7a8e

/* Starts the snow and lets it run in; returns the end of the memory used. */
int snow_create(int base, int file)
{
    Pair skin;
    Task *task;
    Source *source;
    int i, n;

    texture_load_pal4(archive_get_entry(file, 2), 1, SKIN_BANK, &skin, g_work_ram->table);
    for (i = 0; i < (g_system.demo_kind < 0 ? ENBU_SPAWNERS : 1); i++) {
        task =
            task_create(SC_TASK_KIND_SELF_DRAWN, 1, snow_spawner_update, k_task_name_snow_spawner);
        source = (Source *)(task + 1);
        source->skin.image = skin.image;
        source->skin.second = skin.second;
        if (g_system.demo_kind < 0) {
            source->least = 0;
            source->spread = 1;
            source->unk_1C = ENBU_WAIT;
            source->chance = ENBU_CHANCE;
            n = ENBU_FLAKES;
        } else {
            source->least = 0;
            source->spread = 1;
            source->unk_1C = STAGE_WAIT;
            source->chance = STAGE_CHANCE;
            n = STAGE_FLAKES;
        }
        source->uv0 = 0;
        source->uv1 = 0x3f400000;
        source->uv2 = 0x3f403f40;
        source->uv3 = 0x3f40;
        source->ta0 = SC_PVR_TA_SPRITE;
        source->ta1 = SC_PVR_ISP_NEAREST;
        source->ta2 = PVR_TSP_WORD;
        source->ta3 = source->skin.second;
        source->color = SNOW_COLOR;
        source->over = 0;
    }
    source->always = 1;
    g_task_prewarming = 1;
    for (i = n; i > 0; i--) {
        g_task_run_count = 0;
        if (!(i & 63))
            wind_update_turning();
        task_run_all();
    }
    g_task_prewarming = 0;
    source->always = 0;
    return base;
}

extern int texture_free_stage_pages(void), task_adjust_pool_count(int), task_pool_init(int, int);
extern int smoke_texture_create(int base, int file, int *, int *), boats_create_winter(int, int);
extern void breath_emitters_create(int, int), palette_load(int, int, int, int), wind_clear(void),
    wind_init_snow(void);
extern void water_create(int, int, int, float, float, float, float, float, float, int, int);

#define WATER_FIRST_TEXTURE 70
#define WATER_FRAMES 16
#define WATER_STEP 0.3f
#define WATER_RANGE 0.05f
#define WATER_RATE 0.002f
#define PALETTE_START 384
#define PALETTE_COLORS 16

/* Sets up everything of a stage; returns the end of the space it takes at `base`. */
int stage_takamatsu_winter_setup(int base, int file)
{
    unsigned next;
    int at, size, end, image;

    next = g_system_demo_kind < 0 ? ENBU_POOL : STAGE_POOL;
    texture_free_stage_pages();
    next = task_adjust_pool_count(next);
    end = task_pool_init(base, next);
    at = (end + SC_ALIGN_32) & ~SC_ALIGN_32;
    next = at + 8;
    next = smoke_texture_create(next, archive_get_entry(file, 1), &at, &size);
    breath_emitters_create(at, size);
    base = boats_create_winter(next, file);
    next = archive_get_entry(file, 0);
    image = archive_get_entry(file, 3);
    water_create(next, WATER_FIRST_TEXTURE, WATER_FRAMES, 0.0f, 0.0f, WATER_STEP, WATER_RANGE,
                 WATER_RATE, -0.6f, SC_PVR_BLEND_OPAQUE, 0);
    palette_load(image, PALETTE_START, PALETTE_COLORS, 0);
    wind_clear();
    wind_init_snow();
    return snow_create(base, file);
}
