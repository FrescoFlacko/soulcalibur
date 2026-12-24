/* @unit 8c082420-8c082980 @fill NOP:00 -round=zero -speed */
/* Sets up and runs Adrian and the Fortress. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef union {
    unsigned all;
    struct {
        unsigned char b, g, r, a;
    } part;
} Color;
typedef struct {
    int unk_00[5];
    unsigned sx, sy;
    unsigned color;
} Place;
typedef struct {
    int unk_00[12];
    float depth_scale;
    char ta_list, reload_view, on_ground, flip;
    char wide_uvs, fade_ease;
    short frame;
    void *image; /* 0x3C */
    int uvs;
    int ta0, ta1, ta2, ta3; /* 0x44 */
    int unk_54[5];
    Color color; /* 0x68 */
    int unk_6C;
    int seed; /* 0x70 */
    float wave, time, step, base_width, base_height;
} Flame;
typedef struct {
    char unk_00[32];
    Vec4 pos;
    int unk_30[4];
} Task;
typedef struct {
    int unk_00[12];
    int format;
} Image;
typedef struct {
    Image *image;
    int ta3;
    int points;
} Glow;
typedef struct {
    char unk_00[0x17afe0];
    char table[4];
} Memory;
typedef struct {
    int unk_00[8];
    float depth;
    int unk_24[3];
    Vec4 *positions; /* 0x30 */
} Stage;

extern Memory *g_work_ram;
extern Stage g_render_state;
extern Place g_adrian_fortress_torch_places[];
extern char k_task_name_fortress_view[], k_task_name_fortress_torch_flame[],
    g_stage_adrian_fortress_objects[];
extern void texture_free_stage_pages(void), stage_fortress_view_task(void),
    stage_torch_flame_update(void), wind_init_rotating_strong(void), task_run_all(void);
extern int task_pool_init(int, int), archive_get_entry(int, int), rand(void),
    syTmrGenGetCount(void), abs(int);
extern Task *task_create(int, int, void (*)(void), char *);
extern void texture_load_pal4(int, int, int, Glow *, char *);
extern int texture_create_uv_grid(int *, int, int, int, int, int, int, int, int, int, int, int,
                                  int);
extern float math_sin_turns(float), math_get_last_cos(void);
extern void water_create(int, int, int, float, float, float, float, float, float, int, int);
extern void palette_load(int, int, int, int);
extern int stage_objects_create(int, char *);
extern int starfield_create(int, float, float, float, float, float, float, float, char *, float,
                            float);
extern char *starfield_get_catalog(void);

#define TORCH_FRAMES 66
#define TORCH_HALF_FRAMES 33
#define TORCHES 11
#define WIDTH_SCALE 0.615f
#define HEIGHT_SCALE 0.001f
#define GLOW_LIGHT 1.4f
#define GLOW_ALPHA 0.55f
#define TASK_POOL_SIZE 100
#define IMAGE_BANK 19
#define POINTS_COUNT 33
#define POINTS_CELL_WIDTH 39
#define POINTS_CELL_HEIGHT 39
#define POINTS_COLUMNS 6
#define POINTS_SHEET_WIDTH 256
#define POINTS_SHEET_HEIGHT 256
#define PVR_TSP_WORD 0x91a0ed
#define DRIFT_X_KEEP 0.003f
#define DRIFT_Z_KEEP 0.003f
#define WATER_FIRST_TEXTURE 70
#define WATER_FRAMES 16
#define WATER_STEP 0.3f
#define WATER_RANGE 0.25f
#define WATER_RATE 0.01f
#define PALETTE_START 384
#define PALETTE_COLORS 16

/* Sets up the stage's 11 pairs of flames, background scroll, and lighting. */
int stage_adrian_fortress_setup(int base, int file)
{
    Task *t, *child;
    Glow *g;
    Flame *f;
    Place *p;
    Vec4 *pos;
    int i, j, points, end, seed, water_file, palette_file;
    float drift_x, drift_z, wide;

    texture_free_stage_pages();
    base = task_pool_init(base, TASK_POOL_SIZE);
    task_create(SC_TASK_KIND_SELF_DRAWN, 1, stage_fortress_view_task, k_task_name_fortress_view);
    g = (Glow *)(t + 1);
    texture_load_pal4(archive_get_entry(file, 0), 1, IMAGE_BANK, g, &g_work_ram->table[0]);
    end = texture_create_uv_grid(&g->points, base, POINTS_COUNT, POINTS_CELL_WIDTH,
                                 POINTS_CELL_HEIGHT, 1, 1, POINTS_COLUMNS, POINTS_SHEET_WIDTH,
                                 POINTS_SHEET_HEIGHT, 0, 1, 0);
    points = g->points;
    pos = g_render_state.positions;
    p = g_adrian_fortress_torch_places;
    for (i = 0; i < TORCHES; pos++, i++, p++) {
        for (j = 0; j < 2; j++) {
            child = task_create(SC_TASK_KIND_SPRITE, 1, stage_torch_flame_update,
                                k_task_name_fortress_torch_flame);
            f = (Flame *)(child + 1);
            f->seed = j + i * 2;
            *(Vec4 *)(&child->pos.x) = *pos;
            child->pos.w = 1.0f;
            f->image = &f->ta0;
            f->ta0 = SC_PVR_TA_SPRITE_OFFSET;
            f->ta1 = SC_PVR_ISP_NO_DEPTH_WRITE;
            f->ta2 = PVR_TSP_WORD;
            f->ta3 = g->ta3;
            f->color.all = p->color;
            wide = (float)(20 - !j) / 32.0f;
            f->step = wide * (float)f->color.part.r / 128.0f;
            if (!j) {
                f->ta2 |= 0x8c000000;
                f->color.part.a = (unsigned char)((float)f->color.part.a * GLOW_ALPHA);
                f->color.part.r = (unsigned char)((float)f->color.part.r * GLOW_LIGHT);
                f->color.part.g = (unsigned char)((float)f->color.part.g * GLOW_LIGHT);
                f->color.part.b = (unsigned char)((float)f->color.part.b * GLOW_LIGHT);
                f->depth_scale = g_render_state.depth * 0.98f;
                t->pos.y -= f->base_height * 0.07f / 615.0f;
                f->time = (float)(seed = abs(rand() + syTmrGenGetCount()) % TORCH_FRAMES);
                f->base_width = (float)p->sx * WIDTH_SCALE / 40.5f;
                f->base_height = (float)p->sx * HEIGHT_SCALE / 51.0f * (float)p->sy / SC_FIXED_ONE;
            } else {
                f->ta2 |= SC_PVR_BLEND_ADD;
                f->depth_scale = g_render_state.depth * 0.99f;
                f->time = (float)((seed + TORCH_HALF_FRAMES) % TORCH_FRAMES);
                f->base_width = (float)p->sx * WIDTH_SCALE / 58.0f;
                f->base_height = (float)p->sx * HEIGHT_SCALE / 58.0f * (float)p->sy / SC_FIXED_ONE;
            }
            f->on_ground = 1;
            f->uvs = points;
            f->ta_list = 2;
            f->reload_view = 0;
        }
    }
    water_file = archive_get_entry(file, 1);
    palette_file = archive_get_entry(file, 3);
    drift_x = math_sin_turns(0.5f);
    drift_z = math_get_last_cos();
    drift_x *= DRIFT_X_KEEP;
    drift_z *= DRIFT_Z_KEEP;
    water_create(water_file, WATER_FIRST_TEXTURE, WATER_FRAMES, drift_x, drift_z, WATER_STEP,
                 WATER_RANGE, WATER_RATE, -0.849f, SC_PVR_BLEND_OPAQUE, 0);
    palette_load(palette_file, PALETTE_START, PALETTE_COLORS, 0);
    end = stage_objects_create(end, g_stage_adrian_fortress_objects);
    end =
        starfield_create(end, 1.0f / 9.0f, 1.0f / 120.0f, 0.49282369f, 0.74999997f, 2.31481463e-05f,
                         -0.015f, 0.4f, starfield_get_catalog(), 555555.0f, 178987.0f);
    wind_init_rotating_strong();
    return end;
}

void stage_adrian_fortress_update(void)
{
    task_run_all();
}
