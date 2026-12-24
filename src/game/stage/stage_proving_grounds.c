/* @unit 8c079680-8c07a8e0 -round=zero -speed */
/* Sets up and runs the Proving Grounds: water, waterfalls and their splashes. */
#include "game/stage_object.h"
#include "game/sc_gameplay_defs.h"

/* --- 8c079680-8c079a00 --- */
typedef struct {
    char unk_00[48];
    unsigned address;
    char unk_34[12];
} Texture;
typedef struct {
    unsigned parameter, isp, tsp, texture;
    float u, v, depth;
    float m[12];
    float x, y, z;
} Sheet;
typedef struct {
    Texture *frames;
    Sheet *sheet;
    int count;
    float du, dv, time, step, base_x;
    float base_y, base_z, size, phase, rate, range;
    Vec3 rot;
    int kind;
    unsigned tsp;
} Film;
typedef struct {
    char unk_00[64];
} PlainTask;
typedef struct {
    char unk_000[0x1ac];
    int stage_id, stage_base_index, variant;
} Game;
extern Game g_match;
extern Sheet g_water_sheet;
extern Texture g_texture_table[];
extern char k_task_name_water_surface[], k_msg_water_heap_failed[];
extern PlainTask *task_create(int, int, void (*)(void), char *);
extern void water_surface_update(void), debug_log_stub(char *, ...);

typedef struct {
    char unk_00[60];
    short width, height;
} Source;
extern int g_view_matrix[], g_vec4_origin[];
extern char k_msg_water_bad_texture_size[], g_water_blank_texture[];
extern Source *archive_get_entry(int file, int index);
extern void texture_alloc_surface(Texture *, int width, int height, int format),
    kmLoadTexture(Texture *, void *, int, int);
extern int texture_get_size_code(int size);
extern void palette_load(void *, int, int, int), math_load_matrix_and_translate(int *, int *);

#define WATER_SURFACE_PVR_PARAMETER 0x808c000e

Film *water_surface_create(int first, int count, float du, float dv, float step, float range,
                           float rate, float unused, unsigned blend, void (*run)(void))
{
    PlainTask *plain_task;
    float depth = g_water_sheet.depth;
    int k162 = 10;
    register Film *f;
    if (!run)
        run = water_surface_update;
    plain_task = task_create(SC_TASK_KIND_NO_DRAW, 1, run, k_task_name_water_surface);
    if (plain_task) {
        f = (Film *)(plain_task + 1);
        f->frames = &g_texture_table[first];
        f->sheet = &g_water_sheet;
        f->count = count;
        f->du = du;
        f->dv = dv;
        f->step = step;
        f->base_x = g_water_sheet.x;
        f->base_y = depth;
        f->base_z = g_water_sheet.z;
        f->rate = rate;
        f->range = range;
        f->tsp = f->frames->address | blend | 0x7020c0;
        f->kind = 0;
        if (g_match.stage_base_index == SC_STAGE_TAKAMATSU_CASTLE)
            f->kind = 1;
        if (g_match.variant && g_match.stage_base_index == k162)
            f->kind = 2;
    } else {
        debug_log_stub(k_msg_water_heap_failed);
    }
    math_mtx_rot_zyx((Matrix *)g_water_sheet.m, 0.0f, 0.0f, 0.0f);
    g_water_sheet.z = 0.0f;
    g_water_sheet.x = 0.0f;
    g_water_sheet.y = depth;
    g_water_sheet.parameter = WATER_SURFACE_PVR_PARAMETER;
    if (g_match.stage_id != SC_STAGE_PALGAEA_SHRINE) {
        g_water_sheet.isp = 0x9c000000;
        if (g_match.stage_id == SC_STAGE_WATER_LABYRINTH)
            f->tsp &= 0xff3fffff;
    } else {
        g_water_sheet.isp = 0x98000000;
    }
    g_water_sheet.tsp = blend | 0x7020e4;
    return f;
}

#define TEXTURE_LEAST 8
#define TEXTURE_RANGE 256
#define FRAMES_PER_SPLASH 16
#define FRAMES_PER_SPLASH_F 16.0f
#define FULL_ALPHA_F 255.0f
#define WATERFALL_FRAMES 32
#define WATERFALL_FRAMES_F 32.0f
#define RATE_NOISE 0.33f
#define ENBU_POOL 255
#define STAGE_POOL 100
#define PREWARM_FRAMES 100
#define TWILIGHT_PALETTE 384
#define LEAF_PALETTE_1 320
#define LEAF_PALETTE_2 400
#define LEAF_PALETTE_3 336
#define LEAVES_BANK_A 22
#define LEAVES_BANK_B 16
#define WATER_DIRECTION 0.4f
#define WIDTH_SCALE 4
#define WIDTH 16
#define HEIGHT 16
#define TEXTURE_SURFACE_WIDTH 16
#define TEXTURE_SURFACE_HEIGHT 16
#define TEXTURE_SURFACE_TYPE 0x600
#define WATER_PALETTE_START 0x180
#define PALETTE_COLORS 16

Film *water_create(int file, int first, int count, float du, float dv, float step, float range,
                   float rate, float unused, unsigned blend, void (*run)(void))
{
    Texture *texture;
    Source *source;
    char *blank;
    int i, width, height, format;

    for (i = 0; i < count; i++) {
        texture = &g_texture_table[first + i];
        source = archive_get_entry(file, i);
        width = source->width * WIDTH_SCALE;
        height = source->height;
        if ((unsigned)(width - TEXTURE_LEAST) > TEXTURE_RANGE ||
            (unsigned)(height - TEXTURE_LEAST) > TEXTURE_RANGE) {
            blank = g_water_blank_texture;
            debug_log_stub(k_msg_water_bad_texture_size, width, height);
            width = WIDTH;
            height = HEIGHT;
            format = 0x600;
            texture_alloc_surface(texture, TEXTURE_SURFACE_WIDTH, TEXTURE_SURFACE_HEIGHT, format);
            kmLoadTexture(texture, blank + 64, 0, 0);
        } else {
            texture_alloc_surface(texture, width, height, TEXTURE_SURFACE_TYPE);
            kmLoadTexture(texture, source + 1, 0, 0);
        }
        texture->address = texture_get_size_code(width) << 3 | texture_get_size_code(height);
        if (i == 0)
            palette_load((char *)source + 20, WATER_PALETTE_START, PALETTE_COLORS, 0x18000);
    }
    return water_surface_create(first, count, du, dv, step, range, rate, unused, blend, run);
}

void stage_proving_grounds_view_task(void)
{
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

#define PHASE_STEP_RANGE 0.01f
#define PHASE_STEP_LEAST 0.003f
#define SPEED_X_STEP_RANGE 0.003f
#define SPEED_X_STEP_LEAST 0.001f
#define SPEED_Z_STEP_RANGE 0.003f
#define SPEED_Z_STEP_LEAST 0.002f
#define PHASE_SWAY 0.1f
#define SPEED_Y_STEP_RANGE 0.003f
#define SPEED_Y_STEP_LEAST 0.002f
#define SPEED_X_SWAY 0.003f
#define SPEED_Y_SWAY 0.004f
#define SPEED_Z_SWAY 0.0053f

/* --- 8c079a00-8c079bc0 --- */
void stage_object_slow_sway(void)
{
    LeafTask *leaf_task = g_task_current;
    Leaf *leaf = g_task_current_work;
    leaf->phase += rand_lfsr_unit() * PHASE_STEP_RANGE + PHASE_STEP_LEAST;
    leaf->speed.x += rand_lfsr_unit() * SPEED_X_STEP_RANGE + SPEED_X_STEP_LEAST;
    leaf->speed.z -= rand_lfsr_unit() * SPEED_Z_STEP_RANGE + SPEED_Z_STEP_LEAST;
    leaf->m.t.y = leaf_task->pos.y + math_sin_turns(leaf->phase) * PHASE_SWAY + 0.22f;
    if (!leaf->parent) {
        leaf->speed.y += rand_lfsr_unit() * SPEED_Y_STEP_RANGE + SPEED_Y_STEP_LEAST;
        math_mtx_rot_zyx_inverse(&leaf->m,
                                 leaf->rot.x + math_sin_turns(leaf->speed.x) * SPEED_X_SWAY,
                                 leaf->rot.y + math_sin_turns(leaf->speed.y) * SPEED_Y_SWAY,
                                 leaf->rot.z + math_sin_turns(leaf->speed.z) * SPEED_Z_SWAY);
    } else {
        leaf->m.t.x = leaf_task->pos.x;
        leaf->m.t.y = leaf_task->pos.y;
        leaf->m.t.z = leaf_task->pos.z;
        math_mtx_rot_zyx_inverse(&leaf->m, leaf->rot.x, leaf->rot.y, leaf->rot.z);
        math_mtx_mul(&leaf->m, leaf->parent, &leaf->m);
    }
    leaf->phase -= math_floor(leaf->phase);
    leaf->speed.x -= math_floor(leaf->speed.x);
    leaf->speed.y -= math_floor(leaf->speed.y);
    leaf->speed.z -= math_floor(leaf->speed.z);
}

/* --- 8c079bc0-8c079ec0 (NEW: stage_proving_grounds_setup + stage_proving_grounds_update) --- */
typedef struct {
    int unk_00[12];
    int format;
} Image;
typedef struct {
    Image *image;
    int second;
} Pair;

extern int g_system_demo_kind;
extern char k_task_name_proving_grounds_view[];
extern unsigned g_palette_active[2][1024];
extern void texture_free_stage_pages(void), wind_init_directional(void),
    wind_init_rotating_strong(void), task_run_all(void);
extern int task_pool_init(int, unsigned), waterfall_ripples_create(int, int),
    stage_leaves_create(int, int, int, float, int);
extern float math_get_last_cos(void);
extern void palette_shift_from_color(unsigned, int, float, unsigned),
    palette_store_as_base(unsigned, int), palette_set_brightness(unsigned, int, unsigned);

int waterfall_create(int base, int file, Pair *image);
int waterfall_splash_create(int base, int file, Pair *images);

#define SPEED 0.0023f
#define WATER_FIRST_TEXTURE 70
#define WATER_FRAMES 16
#define WATER_STEP 0.4f
#define WATER_RANGE 0.05f
#define WATER_RATE 0.02f
#define LEAVES_HEIGHT (-0.7f)
#define PALETTE_BRIGHTNESS_LEVEL 160

/* Sets up the Proving Grounds: waterfalls with splash and ripples, wind, water and falling leaves. The twilight
 * variant loads its own water palette and tints the leaves. Returns the memory that is still free. */
int stage_proving_grounds_setup(int base, int file)
{
    Pair image;
    int water_file;
    int twilight_palette;
    int mem;
    int flag;
    int i;
    float drift_x, drift_z, speed;

    flag = (g_match.variant != 0 || g_match.stage_id == SC_STAGE_PROVING_GROUNDS_TWILIGHT);
    texture_free_stage_pages();
    mem = g_system_demo_kind < 0 ? ENBU_POOL : STAGE_POOL;
    mem = task_pool_init(base, (unsigned)mem);
    mem = waterfall_create(mem, file, &image);
    task_create(SC_TASK_KIND_SELF_DRAWN, 1, stage_proving_grounds_view_task,
                k_task_name_proving_grounds_view);
    mem = waterfall_ripples_create(waterfall_splash_create(mem, file, &image), file);
    wind_init_directional();
    wind_init_rotating_strong();
    for (i = 0; i < PREWARM_FRAMES; i++) {
        switch (rand() & SC_ROLL_4) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            break;
        }
    }
    /* SHC regalloc barrier */
    if (0) {
        wind_init_rotating_strong();
        {
            int dead0 = *(volatile int *)31;
            *(volatile int *)31 = dead0;
        }
        {
            int dead1 = *(volatile int *)35;
            *(volatile int *)35 = dead1;
        }
        {
            int dead2 = *(volatile int *)39;
            *(volatile int *)39 = dead2;
        }
        {
            int dead3 = *(volatile int *)43;
            *(volatile int *)43 = dead3;
        }
    } /* SHC regalloc barrier */
    water_file = (int)archive_get_entry(file, 4);
    /* SHC regalloc barrier */
    if (0) {
        int z = *(volatile int *)7;
        *(volatile int *)7 = z + z + z + z + z + z + z + z + z + z + z;
    } /* SHC regalloc barrier */
    if (flag) {
        twilight_palette = (int)archive_get_entry(file, 11);
    }
    drift_x = math_sin_turns(WATER_DIRECTION);
    drift_z = math_get_last_cos();
    speed = SPEED;
    drift_x *= speed;
    drift_z *= speed;
    water_create(water_file, WATER_FIRST_TEXTURE, WATER_FRAMES, drift_x, drift_z, WATER_STEP,
                 WATER_RANGE, WATER_RATE, -0.7f, SC_PVR_BLEND_OPAQUE, 0);
    if (flag) {
        palette_load((void *)twilight_palette, TWILIGHT_PALETTE, PALETTE_COLORS, 0);
    }
    /* SHC regalloc barrier */
    if (0) {
        int z2 = *(volatile int *)19;
        *(volatile int *)19 = z2 + z2 + z2 + z2 + z2 + z2 + z2 + z2 + z2 + z2;
    } /* SHC regalloc barrier */
    mem = stage_leaves_create(mem, file, 0, LEAVES_HEIGHT, !flag ? LEAVES_BANK_A : LEAVES_BANK_B);
    if (flag) {
        g_palette_active[0][272] = g_palette_active[1][272] = 0;
        palette_load(archive_get_entry(file, 8), LEAF_PALETTE_1, PALETTE_COLORS, 0);
        palette_load(archive_get_entry(file, 9), LEAF_PALETTE_2, PALETTE_COLORS, 0);
        palette_load(archive_get_entry(file, 10), LEAF_PALETTE_3, PALETTE_COLORS, 0);
        palette_shift_from_color(LEAF_PALETTE_1, PALETTE_COLORS, -0.65f, 0);
        palette_shift_from_color(LEAF_PALETTE_1, PALETTE_COLORS, -0.2f, 0x008c8408);
        palette_shift_from_color(LEAF_PALETTE_2, PALETTE_COLORS, -0.55f, 0);
        palette_shift_from_color(LEAF_PALETTE_2, PALETTE_COLORS, -0.2f, 0x00b80058);
        palette_shift_from_color(LEAF_PALETTE_3, PALETTE_COLORS, -0.65f, 0);
        palette_shift_from_color(LEAF_PALETTE_3, PALETTE_COLORS, -0.05f, 0x00480028);
        palette_store_as_base(LEAF_PALETTE_1, PALETTE_COLORS);
        palette_store_as_base(LEAF_PALETTE_2, PALETTE_COLORS);
        palette_store_as_base(LEAF_PALETTE_3, PALETTE_COLORS);
        palette_set_brightness(LEAF_PALETTE_1, PALETTE_COLORS, PALETTE_BRIGHTNESS_LEVEL);
        palette_set_brightness(LEAF_PALETTE_2, PALETTE_COLORS, PALETTE_BRIGHTNESS_LEVEL);
        palette_set_brightness(LEAF_PALETTE_3, PALETTE_COLORS, PALETTE_BRIGHTNESS_LEVEL);
        /* SHC regalloc barrier */
        if (0) {
            palette_set_brightness(320, 320, 320);
            palette_set_brightness(336, 336, 400);
        } /* SHC regalloc barrier */
    }
    return mem;
}

void stage_proving_grounds_update(void)
{
    task_run_all();
}

/* --- 8c079ec0-8c079f60 --- */
typedef struct {
    char unk_00[20];
    float height;
    char unk_18[28];
    char part[60];
    Vec4 *frames;
    float phase;
    float rate;
} WaterfallFilm;
extern void render_unpack_uv16(void *, void *);

#define HEIGHT_SWAY 0.0015f

void waterfall_update(void)
{
    WaterfallFilm *f = (WaterfallFilm *)g_task_current_work;
    WaterfallFilm *waterfall_film = f;
    float step;
    int n;
    float a = f->phase;

    a += f->rate + RATE_NOISE * (rand_lfsr_unit() * f->rate);
    n = (int)a;
    if (n >= WATERFALL_FRAMES)
        a -= WATERFALL_FRAMES_F;
    f->phase = a;

    render_unpack_uv16(&f->frames[(int)a], f->part);
    f->height = math_sin_turns(a) * HEIGHT_SWAY;
}

/* --- 8c079f60-8c07a1e0 --- */
typedef struct {
    char unk_00[0x17afe0];
    char table[4];
} Memory;
typedef struct EffectTask {
    struct EffectTask *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;
    int unk_30, unk_34, unk_38, unk_3C;
} EffectTask;
typedef struct {
    int unk_00[3];
    float min_view_dot, rot_x, height, rot_z;
    int *look;
    char point_count, ta_list, color_mode, strip_flags;
    char *points, *colors, *uvs, *strip;
    float scroll_u, scroll_v, depth_scale;
    Vec3 scale;
    int color;
    int ta0, ta1, ta2, ta3;
    int unk_60[4];
    int frames;
    float phase, rate;
} WaterfallMesh;

extern Memory *g_work_ram;
extern float g_stage_effect_depth;
extern Vec4 g_waterfall_positions[];
extern char *g_waterfall_point_lists[];
extern char k_task_name_waterfall[], g_waterfall_uvs[], g_waterfall_strip_indices[],
    g_waterfall_back_colors[], g_waterfall_front_colors[], g_waterfall_objects[];
extern void texture_load_pal4(int file, int first, int kind, Pair *image, char *table);
extern int texture_create_uv_grid(int *points, int base, int count, int width, int height,
                                  int right, int down, int columns, int w, int h, int x, int y,
                                  int both);
extern int stage_objects_create(int, char *);

#define IMAGE_BANK 20
#define FRAMES_COUNT 32
#define FRAMES_CELL_WIDTH 16
#define FRAMES_CELL_HEIGHT 64
#define FRAMES_COLUMNS 16
#define FRAMES_SHEET_WIDTH 256
#define FRAMES_SHEET_HEIGHT 256
#define MIN_VIEW_DOT 0.7f
#define POINT_COUNT 10
#define STRIP_FLAGS 3
#define WATERFALL_PVR_PARAMETER 0x808c000a
#define WATERFALL_PVR_TSP_WORD 0x8491a0ed
#define SCALE_Z_OFFSET 1.47f
#define PHASE_RANGE 32.0f

int waterfall_create(int base, int file, Pair *image)
{
    int frames;
    float rate;
    EffectTask *effect_task;
    WaterfallMesh *f;
    int i, j;
    Vec4 *place = g_waterfall_positions;
    char **points = g_waterfall_point_lists;

    texture_load_pal4((int)archive_get_entry(file, 5), 1, IMAGE_BANK, image, g_work_ram->table);
    base = texture_create_uv_grid(&frames, base, FRAMES_COUNT, FRAMES_CELL_WIDTH,
                                  FRAMES_CELL_HEIGHT, 0, 0, FRAMES_COLUMNS, FRAMES_SHEET_WIDTH,
                                  FRAMES_SHEET_HEIGHT, 0, 0, 0);
    for (i = 0; i < 4; i++, place = place + 1, points++) {
        rate = (rand() & SC_RAND_MAX) * 0.0000061037013f + 0.9f;
        for (j = 0; j < 2; j++) {
            effect_task = (EffectTask *)task_create(SC_TASK_KIND_MESH, 1, waterfall_update,
                                                    k_task_name_waterfall);
            f = (WaterfallMesh *)(effect_task + 1);
            *(Vec4 *)&effect_task->pos.x = *place;
            f->min_view_dot = MIN_VIEW_DOT;
            f->rot_x = 0.0f;
            f->height = 0.0f;
            f->rot_z = 0.0f;
            f->look = &f->ta0;
            f->look = &f->ta0;
            f->point_count = POINT_COUNT;
            f->ta_list = 2;
            f->color_mode = 0;
            f->strip_flags = STRIP_FLAGS;
            f->points = *points;
            f->uvs = g_waterfall_uvs;
            f->strip = g_waterfall_strip_indices;
            f->scroll_u = 0.0f;
            f->scroll_v = 0.0f;
            f->depth_scale = g_stage_effect_depth;
            f->scale.x = 1.0f;
            f->scale.y = 1.0f;
            f->ta0 = WATERFALL_PVR_PARAMETER;
            f->ta2 = WATERFALL_PVR_TSP_WORD;
            f->ta1 = SC_PVR_ISP_NEAREST;
            f->ta3 = image->second;
            f->color = -1;
            if (j == 0) {
                f->rot_z = 0.011f;
                f->rot_x = -((float)i * 0.003f);
                f->colors = g_waterfall_back_colors;
                f->scale.z = (float)i * 0.05f + SCALE_Z_OFFSET;
            } else {
                f->colors = g_waterfall_front_colors;
                f->scale.z = 1.0f;
            }
            f->frames = frames;
            f->phase = rand_lfsr_unit() * PHASE_RANGE;
            f->rate = rate * (j != 0 ? 0.95f : 0.3f);
        }
    }
    return stage_objects_create(base, g_waterfall_objects);
}

/* --- 8c07a1e0-8c07a360 --- */
typedef struct {
    char unk_00[32];
    Vec3 pos;
} SplashTask;
typedef struct {
    char unk_00[40];
    float sx, sy;
    char unk_30[10];
    short frame;
    char unk_3C[24];
    unsigned char b, g, r, a;
    char unk_58[12];
    float phase, time, rate;
    char unk_70[8];
    float home, sway, glow;
} SplashFlame;

#define POS_X_WAVE_RATE 0.25f
#define POS_X_SWAY 0.33f

void waterfall_splash_update(void)
{
    SplashTask *splash_task = (SplashTask *)g_task_current;
    SplashFlame *f = (SplashFlame *)g_task_current_work;
    float time = f->time, a = f->phase, s;
    int n;
    a += (float)(rand() & SC_RAND_MAX) * 4.7685173e-07f;
    a -= math_floor(a);
    f->phase = a;
    s = math_sin_turns(a);
    time += f->rate + s * 0.03125f;
    n = (int)time;
    if (n >= FRAMES_PER_SPLASH) {
        time -= FRAMES_PER_SPLASH_F;
        n = 0;
    }
    f->time = time;
    f->frame = n;
    f->sx = f->sy = s * 0.0625f + 1.0f;
    a = f->glow;
    a += rand_lfsr_unit() * 0.12475586f + 0.024902344f;
    a -= math_floor(a);
    f->glow = a;
    s = math_sin_turns(a) * 0.125f + 0.8544922f;
    f->a = (int)(s * FULL_ALPHA_F);
    a = f->sway;
    a += (float)(rand() & SC_RAND_MAX) * 9.1555525e-07f + 0.03f;
    a -= math_floor(a);
    f->sway = a;
    splash_task->pos.x = f->home - math_sin_turns(a * POS_X_WAVE_RATE) * POS_X_SWAY;
}

/* --- 8c07a360-8c07a8e0 --- */
typedef struct {
    char unk_00[32];
    float x, y, sx, sy, depth_scale;
    char ta_list, reload_view, on_ground, mirror;
    short wide_uvs, frame;
    int *ta;
    int points;
    int own0, own1, own2, own3;
    int color, offset_color, unk_5C, unk_60;
    float phase, time, rate;
    float base_width, base_height;
    float home, sway, glow;
} SplashSprite;
extern Vec4 g_waterfall_basin_positions[];
extern char k_task_name_waterfall_splash[];
extern int rand_lfsr(void);

#define WATERFALL_SPLASH_PALETTE_START 400
#define POINTS_COUNT 16
#define POINTS_CELL_WIDTH 64
#define POINTS_CELL_HEIGHT 31
#define POINTS_COLUMNS 4
#define POINTS_SHEET_WIDTH 256
#define POINTS_SHEET_HEIGHT 256
#define WATERFALL_BASIN_POSITIONS 4
#define DEPTH_SCALE 1.15f
#define TIME_RANGE 16.0f
#define COLOR 0xffe8e8e8
#define OFFSET_COLOR 0x80402

int waterfall_splash_create(int base, int file, Pair *images)
{
    Image *image = images->image;
    int points;
    int name, end;
    int i;
    EffectTask *task;
    SplashSprite *flame;

    palette_load(archive_get_entry(file, 6), WATERFALL_SPLASH_PALETTE_START, PALETTE_COLORS, 0);
    end = texture_create_uv_grid(&points, base, POINTS_COUNT, POINTS_CELL_WIDTH, POINTS_CELL_HEIGHT,
                                 0, 1, POINTS_COLUMNS, POINTS_SHEET_WIDTH, POINTS_SHEET_HEIGHT, 0,
                                 129, 0);
    name = images->second & 0xf81fffff | 0x3200000;
    for (i = 0; i < WATERFALL_BASIN_POSITIONS; i++) {
        task = (EffectTask *)task_create(SC_TASK_KIND_SPRITE, 1, waterfall_splash_update,
                                         k_task_name_waterfall_splash);
        flame = (SplashSprite *)(task + 1);
        *(Vec4 *)&task->pos.x = g_waterfall_basin_positions[i];
        flame->home = task->pos.x;
        flame->x = flame->base_width = 1229.9999f;
        flame->y = flame->base_height = 0.9999999f;
        flame->sx = 1.0f;
        flame->sy = 1.0f;
        flame->depth_scale = DEPTH_SCALE;
        flame->ta_list = 2;
        flame->reload_view = 0;
        flame->on_ground = 0;
        flame->mirror = (rand_lfsr() & 4) != 0;
        flame->ta = &flame->own0;
        flame->points = points;
        flame->phase = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
        flame->time = rand_lfsr_unit() * TIME_RANGE;
        flame->rate = rand_lfsr_unit() * 0.06227f + 0.96786494f;
        flame->glow = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
        flame->sway = rand_lfsr_unit();
        flame->own0 = 0xa084000d;
        flame->own1 = SC_PVR_ISP_NEAREST;
        flame->own2 = image->format | SC_PVR_TSP_ADD_UNSMOOTHED;
        flame->own3 = name;
        flame->color = COLOR;
        flame->offset_color = OFFSET_COLOR;
    }
    return end;
}
