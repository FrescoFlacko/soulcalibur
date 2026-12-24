/* @unit 8c0892c0-8c089c20 @fill NOP:00 -round=zero -speed */
/* Sets up and runs the Water Labyrinth: ripples and light on the water. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    int unk_00[7];
    unsigned int address;
    int unk_20[8];
} Texture;

typedef struct {
    int unk_00[2];
    int tsp, texture;
    float u, v;
    int unk_18;
    Mtx matrix; /* 0x1C */
} Quad;

typedef struct {
    int unk_000, unk_004;
    float phase_a, phase_b, phase_c;
    short *source2, *target2, *source, *target;
} Effect;

typedef struct {
    Texture *texture;
    Quad *quad;
    int count;
    float u_phase;
    float v_phase;
    float time;
    float step;
    int unk_01C;
    float base_y;
    int unk_024;
    float height;
    float wave_phase;
    float wave_rate;
    float range;
    float rot_x;
    float rot_y;
    float rot_z;
    int unk_044;
    int tsp;
} Panel;

typedef short Row[11];
typedef struct {
    Row row[8];
} Palettes;
typedef struct {
    int unk_000[112];
    Palettes *colours; /* 0x1C0 */
    short palette[8][44]; /* 0x1C4 */
} Game;
extern Game g_match[];

typedef struct {
    int unk_00[12];
    unsigned int format;
} SkinTexture;
typedef struct {
    SkinTexture *texture;
    int second;
    unsigned int tsp;
} Skin;

/* One ripple that drifts away from the fighter. */
typedef struct {
    float rot_x, rot_y, rot_z;
    short ta_list;
    unsigned char rotation_mode, fade_ease, point_count, own_uvs, own_points;
    int *packet; /* 0x14 */
    int color;
    int offset_color;
    float unk_20, unk_24;
    int unk_28[2];
    void *shape; /* 0x30 */
    int unk_34;
    float size; /* 0x38 */
    int unk_3C[10];
    float unk_64, unk_68, unk_6C;
    unsigned int skins; /* 0x70 */
    int frame;
    unsigned int parameter; /* 0x78 */
    int isp;
    unsigned int tsp;
    int texture;
    int unk_88[4];
    float time; /* 0x98 */
} Flame;

/* The task that starts them. */
typedef struct {
    Skin skin;
    unsigned int skins; /* 0x0C */
    float wait;
    float phase_a, unk_18, phase_b;
} Source;

typedef struct {
    int unk_00;
    float phase_a, phase_b;
    int unk_0C;
    Skin skin; /* 0x10, its last word is the first skin entry */
    int unk_1C[4];
    float frame;
    void *shape; /* 0x30 */
    float height_slope, side_spread, front_spread;
} Ring;

typedef struct {
    int unk_00[6];
    int angle; /* 0x18 */
    int unk_1C[3];
    float unk_28;
    int unk_2C[13];
    float x, y, z; /* 0x60 */
} Player;

extern Task *g_task_current;
extern int g_task_paused;
extern float g_stage_effect_depth;
extern char *g_stage_position_list;
extern struct {
    char unk_000000[0x17AFE0];
    char table[4];
} * g_work_ram;
extern int g_light_blur_ring_shape_a[], g_light_blur_ring_shape_b[], g_water_ripple_quad_points[];
extern char k_task_name_water_ripple[], k_task_name_water_ripple_spawner[],
    k_task_name_ring_edge_splash[];
extern Panel *g_task_current_work;
extern Task *task_create(int group, int priority, void (*update)(void), char *name);
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float rand_lcg_unit(void);
extern float math_floor(float angle);
extern float math_sin_turns(float angle);
extern float math_cos_turns(float angle);
extern int rand(void);
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
extern void stage_water_labyrinth_light_blur_update(void);
extern void math_mtx_rot_zyx(Mtx *matrix, float x, float y, float z);
extern char k_task_name_water_labyrinth_light_blur[];
extern void task_destroy(Task *task, int mode);
extern Player *stage_drift_get_state(void);
extern unsigned int texture_create_uv_grid(unsigned int *out, unsigned int base, int count, int a,
                                           int b, int c, int d, int e, int w, int h, int x, int y,
                                           int both);
extern void texture_load_pal4(int file, int, int, Skin *skin, char *table);
extern int archive_get_entry(int file, int index);
extern void texture_free_stage_pages(void);
extern void wind_init_rotating_strongest(void);
extern int task_pool_init(int memory, int size);
extern unsigned int stage_objects_create_default(int memory);
extern void water_create(int, int, int, float, float, float, float, float, float, int,
                         void (*)(void));
extern int candles_create(unsigned int skins, int file, char *, int, int, int, int, int);
extern void palette_shift_from_color(int, int, int, float);
extern void ring_edge_splash_update(void);
extern void task_run_all(void);
extern int syTmrGenGetCount(void);
extern void rand_lfsr(void);

unsigned int stage_water_labyrinth_light_blur_create(unsigned int skins)
{
    Task *task = task_create(SC_TASK_KIND_NO_DRAW, 1, stage_water_labyrinth_light_blur_update,
                             k_task_name_water_labyrinth_light_blur);
    Effect *work = (Effect *)(task + 1);
    Game *game = &g_match[0];
    register Palettes *colours = game->colours;

    work->unk_000 = 0;
    work->unk_004 = 1;
    work->source2 = colours->row[5];
    work->target2 = game->palette[1];
    work->source = colours->row[1];
    work->target = game->palette[0];
    work->phase_a = rand_lfsr_unit();
    work->phase_b = RANDOM(1.0f);
    work->phase_c = rand_lcg_unit();
    return skins;
}

#define WATER_SURFACE_RIPPLE_SCALE_ANGLE_STEP_RANGE 0.0075f
#define WATER_SURFACE_RIPPLE_SCALE_ANGLE_STEP_LEAST 0.005f
#define ANGLE_SWAY 0.05f
#define QUAD_SWAY 0.05f

void water_surface_ripple_scale_update(void)
{
    Panel *panel = g_task_current_work;
    Quad *quad;
    Texture *texture;
    float frame;
    float speed;
    float angle;
    float base;
    int cell;
    Panel *same;
    int count;

    frame = panel->time;
    same = panel;
    speed = same->step;
    frame += speed;
    cell = frame;
    if (speed > 0) {
        if (cell >= panel->count) {
            cell = 0;
            frame -= (float)panel->count;
        }
    } else if (frame < 0) {
        count = panel->count;
        cell = count - 1;
        frame += (float)count;
    }
    panel->time = frame;
    quad = panel->quad;
    angle = panel->u_phase;
    angle += RANDOM(WATER_SURFACE_RIPPLE_SCALE_ANGLE_STEP_RANGE) +
             WATER_SURFACE_RIPPLE_SCALE_ANGLE_STEP_LEAST;
    angle -= math_floor(angle);
    panel->u_phase = angle;
    quad->u = 1.0f + math_sin_turns(angle) * ANGLE_SWAY;
    angle = panel->v_phase;
    angle += WATER_SURFACE_RIPPLE_SCALE_ANGLE_STEP_LEAST +
             rand_lcg_unit() * WATER_SURFACE_RIPPLE_SCALE_ANGLE_STEP_RANGE;
    angle -= math_floor(angle);
    panel->v_phase = angle;
    quad->v = 1.0f + math_cos_turns(angle) * QUAD_SWAY;
    texture = &panel->texture[cell];
    quad->texture = 0xAB000000 | ((texture->address >> 3) & SC_PVR_TEXTURE_ADDRESS);
    angle = panel->wave_phase;
    angle += rand_lfsr_unit() * panel->wave_rate;
    panel->wave_phase = angle;
    base = panel->range;
    quad->matrix.f[13] = panel->height = panel->base_y - base + math_sin_turns(angle) * base;
    quad->matrix.f[12] = 0;
    quad->matrix.f[14] = 0;
    math_mtx_rot_zyx(&quad->matrix, panel->rot_x, panel->rot_y, panel->rot_z);
    quad->tsp = panel->tsp;
}

#define FRAME_STEP_LEAST 0.25f
#define FRAME_STEP_RANGE 0.175f

void water_ripple_update(void)
{
    Task *task = g_task_current;
    Flame *work = (Flame *)g_task_current_work;
    float frame;
    int count;

    frame = work->time;
    frame += FRAME_STEP_LEAST + rand_lfsr_unit() * FRAME_STEP_RANGE;
    count = frame;
    if (count >= 32) {
        task_destroy(task, 0);
        return;
    }
    work->time = frame;
    work->frame = count;
    if (task->frames)
        work->rot_y += (rand() & SC_RAND_MAX) * 3.0518507e-7f;
    else
        work->rot_y -= rand_lcg_unit() * 0.01f;
}

#define WATER_RIPPLE_SPAWNER_ANGLE_STEP_LEAST (100.0f / 32768.0f)
#define POS_Y_RANGE 0.05f
#define POS_Y_OFFSET (-0.9f)
#define POINT_COUNT 4
#define COLOR 0xFFCCDDEE
#define SIZE_SCALE 0.95f
#define WAIT_RANGE 8.0f
#define WAIT_LEAST 5.0f

/* Creates a ripple on the water every 5 to 13 frames, somewhere ahead of the drifting raft. */
void water_ripple_spawner_update(void)
{
    Task *task = g_task_current;
    Source *work = (Source *)g_task_current_work;
    Player *player = stage_drift_get_state();
    Task *child;
    Flame *flame;
    float angle, wait, step, sine, cosine;

    if (task->param == 0) {
        work->unk_18 = player->unk_28;
        task->param++;
    }
    if (g_task_paused)
        return;
    angle = work->phase_b;
    angle += rand_lcg_unit() * 0.000765031495f;
    angle -= math_floor(angle);
    work->phase_b = angle;
    math_sin_turns(angle);
    angle = work->phase_a;
    angle += rand_lfsr_unit() * 0.00457763672f + (WATER_RIPPLE_SPAWNER_ANGLE_STEP_LEAST);
    angle -= math_floor(angle);
    work->phase_a = angle;
    wait = work->wait;
    wait -= 1.0f;
    if (wait < 0.0f) {
        child = task_create(SC_TASK_KIND_FACE, 1, water_ripple_update, k_task_name_water_ripple);
        if (child) {
            flame = (Flame *)(child + 1);
            fsca(0x8000 - player->angle, &sine, &cosine);
            child->pos.y = player->y + rand_lfsr_unit() * POS_Y_RANGE + POS_Y_OFFSET;
            step = sine * 15.0f + rand_lcg_unit() * 40.0f - 20.0f;
            child->pos.x = player->x + step;
            step = cosine * 25.0f + rand_lfsr_unit() * 50.0f - 35.0f;
            child->pos.z = player->z + step;
            child->pos_w = 1.0f;
            flame->rot_x = 0.0f;
            flame->rot_z = 0.0f;
            flame->rot_y = RANDOM(1.0f);
            flame->ta_list = 2;
            flame->rotation_mode = 129;
            flame->fade_ease = 1;
            flame->point_count = POINT_COUNT;
            flame->own_uvs = 1;
            flame->own_points = 1;
            flame->packet = (int *)&flame->parameter;
            flame->color = COLOR;
            flame->offset_color = 0;
            flame->shape = g_water_ripple_quad_points;
            flame->size = g_stage_effect_depth * SIZE_SCALE;
            flame->skins = work->skins;
            flame->parameter = SC_PVR_TA_POLYGON;
            flame->isp = SC_PVR_ISP_SPRITE;
            flame->tsp = work->skin.tsp;
            flame->texture = work->skin.second;
            task->frames = rand() & 1;
        }
        wait = rand_lcg_unit() * WAIT_RANGE + WAIT_LEAST;
    }
    work->wait = wait;
}

#define SKINS_COUNT 32
#define SKINS_CELL_WIDTH 32
#define SKINS_CELL_HEIGHT 32
#define SKINS_COLUMNS 4
#define SKINS_SHEET_WIDTH 128
#define SKINS_SHEET_HEIGHT 128
#define WATER_RIPPLE_SPAWNER_SKIN_BANK 18
#define PVR_TSP_WORD 0x8411A0C0

int water_ripple_spawner_create(int file, unsigned int skins)
{
    Task *task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, water_ripple_spawner_update,
                             k_task_name_water_ripple_spawner);
    Source *work = (Source *)(task + 1);

    skins = texture_create_uv_grid(&work->skins, skins, SKINS_COUNT, SKINS_CELL_WIDTH,
                                   SKINS_CELL_HEIGHT, 0, 0, SKINS_COLUMNS, SKINS_SHEET_WIDTH,
                                   SKINS_SHEET_HEIGHT, 0, 0, 1);
    texture_load_pal4(file, 1, WATER_RIPPLE_SPAWNER_SKIN_BANK, &work->skin, g_work_ram->table);
    work->skin.tsp = work->skin.texture->format | PVR_TSP_WORD;
    return skins;
}

/* Step both generators a time-dependent number of times. */
void stage_water_labyrinth_update(void)
{
    int i;

    task_run_all();
    for (i = (unsigned char)syTmrGenGetCount(); i > 0; i--) {
        rand();
        rand_lfsr();
    }
}

typedef struct {
    Task task;
    Ring work;
} RingTask;

#define TASK_POOL_SIZE 300
#define WATER_FIRST_TEXTURE 70
#define WATER_FRAMES 16
#define WATER_STEP 0.4321f
#define FRAMES_COUNT 16
#define FRAMES_CELL_WIDTH 64
#define FRAMES_CELL_HEIGHT 63
#define FRAMES_COLUMNS 4
#define FRAMES_SHEET_WIDTH 256
#define FRAMES_SHEET_HEIGHT 256
#define WATER_LABYRINTH_SKIN_BANK 19
#define FRAME_RANGE 16.0f
#define SIDE_SPREAD 0.011f
#define CANDLES_COUNT 8
#define CANDLES_GLOW (-4455)
#define PALETTE_START 272
#define PALETTE_COLORS 16
#define PALETTE_SHIFT_COLOR 32
#define PALETTE_SHIFT_LEVEL 0.7f

int stage_water_labyrinth_setup(int memory, int file)
{
    unsigned int skins;
    int model;
    Task *task;
    Ring *work;
    int i;
    float zero, one;

    texture_free_stage_pages();
    wind_init_rotating_strongest();
    skins = stage_objects_create_default(task_pool_init(memory, TASK_POOL_SIZE));
    model = archive_get_entry(file, 0);
    zero = 0.0f;
    one = 0.0f;
    water_create(model, WATER_FIRST_TEXTURE, WATER_FRAMES, zero, one, WATER_STEP, 0.0f, 0.0f, 0.0f,
                 SC_PVR_BLEND_ADD, water_surface_ripple_scale_update);
    for (i = 0; i < 2; i++) {
        task = task_create(SC_TASK_KIND_PRIMITIVES, 1, ring_edge_splash_update,
                           k_task_name_ring_edge_splash);
        work = (Ring *)(task + 1);
        skins = texture_create_uv_grid(&work->skin.tsp, skins, FRAMES_COUNT, FRAMES_CELL_WIDTH,
                                       FRAMES_CELL_HEIGHT, 0, 1, FRAMES_COLUMNS, FRAMES_SHEET_WIDTH,
                                       FRAMES_SHEET_HEIGHT, 0, 1, 1);
        texture_load_pal4(archive_get_entry(file, 4), 1, WATER_LABYRINTH_SKIN_BANK, &work->skin,
                          g_work_ram->table);
        work->unk_00 = 2;
        work->phase_a = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
        work->phase_b = rand_lfsr_unit();
        work->frame = rand_lcg_unit() * FRAME_RANGE;
        if (i == 0) {
            work->shape = g_light_blur_ring_shape_a;
            work->height_slope = 0.0135f;
            work->side_spread = 0.0f;
            work->front_spread = 0.0001f;
        } else {
            work->shape = g_light_blur_ring_shape_b;
            work->height_slope = 0.0222f;
            work->side_spread = SIDE_SPREAD;
            work->front_spread = 0.01f;
        }
    }
    if (0)
        *(float *)4 = 16.0f; /* SHC regalloc barrier */
    if (0) {
        *(float *)4 = 0.011f;
        *(float *)8 = 0.011f;
    } /* SHC regalloc barrier */
    if (0)
        work->unk_00 = i; /* SHC regalloc barrier */
    skins = stage_water_labyrinth_light_blur_create(skins);
    for (;;) {
        break;
    } /* SHC regalloc barrier */
    memory = candles_create(skins, file, g_stage_position_list + 640, CANDLES_COUNT, 1, 16, -1,
                            CANDLES_GLOW);
    palette_shift_from_color(PALETTE_START, PALETTE_COLORS, PALETTE_SHIFT_COLOR,
                             PALETTE_SHIFT_LEVEL);
    if (0)
        archive_get_entry(7, 7); /* SHC regalloc barrier */
    model = archive_get_entry(file, 3);
    memory = water_ripple_spawner_create(model, memory);
    return memory;
}
