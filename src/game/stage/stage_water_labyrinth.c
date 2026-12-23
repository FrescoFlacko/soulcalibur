/* @unit 8c0892c0-8c089c20 @fill NOP:00 -round=zero -speed */
#include "game/stage_task.h"

typedef struct { int unk_00[7]; unsigned int address; int unk_20[8]; } Texture;

typedef struct {
    int unk_00[2];
    int tsp, texture;
    float u, v;
    int unk_18;
    Mtx matrix;                     /* 0x1C */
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
typedef struct { Row row[8]; } Palettes;
typedef struct {
    int unk_000[112];
    Palettes *colours;              /* 0x1C0 */
    short palette[8][44];           /* 0x1C4 */
} Game;
extern Game g_match[];

typedef struct { int unk_00[12]; unsigned int format; } SkinTexture;
typedef struct { SkinTexture *texture; int second; unsigned int tsp; } Skin;

/* One flame that drifts away from the fighter. */
typedef struct {
    float rot_x, rot_y, rot_z;
    short ta_list;
    unsigned char rotation_mode, fade_ease, point_count, own_uvs, own_points;
    int *packet;                    /* 0x14 */
    int color;
    int offset_color;
    float unk_20, unk_24;
    int unk_28[2];
    void *shape;                    /* 0x30 */
    int unk_34;
    float size;                     /* 0x38 */
    int unk_3C[10];
    float unk_64, unk_68, unk_6C;
    unsigned int skins;             /* 0x70 */
    int frame;
    unsigned int parameter;         /* 0x78 */
    int isp;
    unsigned int tsp;
    int texture;
    int unk_88[4];
    float time;                     /* 0x98 */
} Flame;

/* The task that starts them. */
typedef struct {
    Skin skin;
    unsigned int skins;             /* 0x0C */
    float wait;
    float phase_a, unk_18, phase_b;
} Source;

typedef struct {
    int unk_00;
    float phase_a, phase_b;
    int unk_0C;
    Skin skin;                      /* 0x10, its last word is the first skin entry */
    int unk_1C[4];
    float frame;
    void *shape;                    /* 0x30 */
    float height_slope, side_spread, front_spread;
} Ring;

typedef struct {
    int unk_00[6];
    int angle;                      /* 0x18 */
    int unk_1C[3];
    float unk_28;
    int unk_2C[13];
    float x, y, z;                  /* 0x60 */
} Player;

extern Task *g_task_current;
extern int g_task_paused;
extern float g_stage_effect_depth;
extern char *g_stage_position_list;
extern struct { char unk_000000[0x17AFE0]; char table[4]; } *g_work_ram;
extern int g_light_blur_ring_shape_a[], g_light_blur_ring_shape_b[], g_water_ripple_quad_points[];
extern char k_task_name_water_ripple[], k_task_name_water_ripple_spawner[], k_task_name_ring_edge_splash[];
extern Panel *g_task_current_work;
extern Task *task_create(int group, int priority, void (*update)(void), char *name);
extern float rand_lfsr_unit(void);        /* random, 0 to 1 */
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
extern unsigned int texture_create_uv_grid(unsigned int *out, unsigned int base, int count, int a, int b, int c, int d, int e,
                                 int w, int h, int x, int y, int both);
extern void texture_load_pal4(int file, int, int, Skin *skin, char *table);
extern int archive_get_entry(int file, int index);
extern void texture_free_stage_pages(void);
extern void wind_init_rotating_strongest(void);
extern int task_pool_init(int memory, int size);
extern unsigned int stage_objects_create_default(int memory);
extern void water_create(int, int, int, float, float, float, float, float, float, int, void (*)(void));
extern int candles_create(unsigned int skins, int file, char *, int, int, int, int, int);
extern void palette_shift_from_color(int, int, int, float);
extern void ring_edge_splash_update(void);
extern void task_run_all(void);
extern int syTmrGenGetCount(void);
extern void rand_lfsr(void);

unsigned int stage_water_labyrinth_light_blur_create(unsigned int skins)
{
    Task *task = task_create(0, 1, stage_water_labyrinth_light_blur_update, k_task_name_water_labyrinth_light_blur);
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
    angle += RANDOM(0.0075f) + 0.005f;
    angle -= math_floor(angle);
    panel->u_phase = angle;
    quad->u = 1.0f + math_sin_turns(angle) * 0.05f;
    angle = panel->v_phase;
    angle += 0.005f + rand_lcg_unit() * 0.0075f;
    angle -= math_floor(angle);
    panel->v_phase = angle;
    quad->v = 1.0f + math_cos_turns(angle) * 0.05f;
    texture = &panel->texture[cell];
    quad->texture = 0xAB000000 | ((texture->address >> 3) & 0x1FFFFF);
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

void water_ripple_update(void)
{
    Task *task = g_task_current;
    Flame *work = (Flame *)g_task_current_work;
    float frame;
    int count;

    frame = work->time;
    frame += 0.25f + rand_lfsr_unit() * 0.175f;
    count = frame;
    if (count >= 32) {
        task_destroy(task, 0);
        return;
    }
    work->time = frame;
    work->frame = count;
    if (task->frames)
        work->rot_y += (rand() & 0x7FFF) * 3.0518507e-7f;
    else
        work->rot_y -= rand_lcg_unit() * 0.01f;
}

void water_ripple_spawner_update(void)
{
    Task *task = g_task_current;
    Source *work = (Source *)g_task_current_work;
    Player *player = stage_drift_get_state();
    Task *child;
    Flame *flame;
    float angle, wait, step, s, c;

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
    angle += rand_lfsr_unit() * 0.00457763672f + (100.0f / 32768.0f);
    angle -= math_floor(angle);
    work->phase_a = angle;
    wait = work->wait;
    wait -= 1.0f;
    if (wait < 0.0f) {
        child = task_create(4, 1, water_ripple_update, k_task_name_water_ripple);
        if (child) {
            flame = (Flame *)(child + 1);
            fsca(0x8000 - player->angle, &s, &c);
            child->pos.y = player->y + rand_lfsr_unit() * 0.05f + -0.9f;
            step = s * 15.0f + rand_lcg_unit() * 40.0f - 20.0f;
            child->pos.x = player->x + step;
            step = c * 25.0f + rand_lfsr_unit() * 50.0f - 35.0f;
            child->pos.z = player->z + step;
            child->pos_w = 1.0f;
            flame->rot_x = 0.0f;
            flame->rot_z = 0.0f;
            flame->rot_y = RANDOM(1.0f);
            flame->ta_list = 2;
            flame->rotation_mode = 129;
            flame->fade_ease = 1;
            flame->point_count = 4;
            flame->own_uvs = 1;
            flame->own_points = 1;
            flame->packet = (int *)&flame->parameter;
            flame->color = 0xFFCCDDEE;
            flame->offset_color = 0;
            flame->shape = g_water_ripple_quad_points;
            flame->size = g_stage_effect_depth * 0.95f;
            flame->skins = work->skins;
            flame->parameter = 0x80880009;
            flame->isp = 0xCA400000;
            flame->tsp = work->skin.tsp;
            flame->texture = work->skin.second;
            task->frames = rand() & 1;
        }
        wait = rand_lcg_unit() * 8.0f + 5.0f;
    }
    work->wait = wait;
}

int water_ripple_spawner_create(int file, unsigned int skins)
{
    Task *task = task_create(8, 1, water_ripple_spawner_update, k_task_name_water_ripple_spawner);
    Source *work = (Source *)(task + 1);

    skins = texture_create_uv_grid(&work->skins, skins, 32, 32, 32, 0, 0, 4, 128, 128, 0, 0, 1);
    texture_load_pal4(file, 1, 18, &work->skin, g_work_ram->table);
    work->skin.tsp = work->skin.texture->format | 0x8411A0C0;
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

typedef struct { Task task; Ring work; } RingTask;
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
    skins = stage_objects_create_default(task_pool_init(memory, 300));
    model = archive_get_entry(file, 0);
    zero = 0.0f;
    one = 0.0f;
    water_create(model, 70, 16, zero, one, 0.4321f, 0.0f, 0.0f, 0.0f, 0x84000000, water_surface_ripple_scale_update);
    for (i = 0; i < 2; i++) {
        task = task_create(7, 1, ring_edge_splash_update, k_task_name_ring_edge_splash);
        work = (Ring *)(task + 1);
        skins = texture_create_uv_grid(&work->skin.tsp, skins, 16, 64, 63, 0, 1, 4, 256, 256, 0, 1, 1);
        texture_load_pal4(archive_get_entry(file, 4), 1, 19, &work->skin, g_work_ram->table);
        work->unk_00 = 2;
        work->phase_a = (rand() & 0x7FFF) * 0.00003051851f;
        work->phase_b = rand_lfsr_unit();
        work->frame = rand_lcg_unit() * 16.0f;
        if (i == 0) {
            work->shape = g_light_blur_ring_shape_a;
            work->height_slope = 0.0135f;
            work->side_spread = 0.0f;
            work->front_spread = 0.0001f;
        } else {
            work->shape = g_light_blur_ring_shape_b;
            work->height_slope = 0.0222f;
            work->side_spread = 0.011f;
            work->front_spread = 0.01f;
        }
    }
    if (0) *(float *)4 = 16.0f; /* SHC regalloc barrier */
    if (0) { *(float *)4 = 0.011f; *(float *)8 = 0.011f; }
    if (0) work->unk_00 = i;
    skins = stage_water_labyrinth_light_blur_create(skins);
    for (;;) { break; }
    memory = candles_create(skins, file, g_stage_position_list + 640, 8, 1, 16, -1, -4455);
    palette_shift_from_color(272, 16, 32, 0.7f);
    if (0) archive_get_entry(7, 7); /* SHC regalloc barrier */
    model = archive_get_entry(file, 3);
    memory = water_ripple_spawner_create(model, memory);
    return memory;
}
