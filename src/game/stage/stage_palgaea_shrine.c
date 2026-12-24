/* @unit 8c075b40-8c077120 @fill NOP:00 -round=zero -speed */
/* Sets up and runs Palgaea Shrine: lava falls, gas flames and gas puffs. */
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
typedef struct {
    int unk_00[12];
    int format;
} FormatTexture;
typedef struct {
    char unk_00[0x17afe0];
    char table[4];
} Game;
extern Game *g_work_ram;
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern int archive_get_entry(int file, int index);

extern int texture_create_uv_grid(void *points, int base, int count, int a, int b, int c, int d,
                                  int e, int w, int h, int x, int y, int both);
extern float rand_lfsr_unit(void);
extern int rand(void);
typedef struct {
    int unk_00[3];
    float height; /* 0x0C */
    int unk_10[3];
    int *draw; /* 0x1C */
    char count, ta_list, color_mode, strip_flags; /* 0x20 */
    Vec4 *points; /* 0x24 */
    void *order, *shades, *coords; /* 0x28 */
    int unk_34[2];
    float depth_scale;
    Vec3 scale; /* 0x40 */
    int unk_4C;
    int ta0, ta1, ta2, ta3; /* 0x50 */
    int unk_60[4];
    void *frames; /* 0x70 */
    float phase, rate, a, b;
    int flicker; /* 0x84 */
    float time;
} Glow;
typedef struct {
    short v[44];
} PaletteHalf;
typedef struct {
    short head[11];
    PaletteHalf half[2];
} Pose;
typedef struct {
    char unk_000[0x1ac];
    int stage_id, stage_base_index, variant, unk_1B8[2];
    Pose *pose;
    PaletteHalf half[2];
} Match;
extern Match g_match;
extern void *g_task_current_work;
typedef struct {
    float high, low;
} Dim;
typedef struct {
    FormatTexture *image;
    int second;
} Skin;
extern void texture_load_pal4(int file, int first, int kind, Skin *image, char *table);
extern Vec4 *g_stage_position_list;
extern float g_stage_effect_depth;
extern int g_palette_dirty_banks;
extern char k_task_name_lava_fall[], g_lava_fall_vertex_colors[], g_lava_fall_strip_rear[],
    g_lava_fall_uvs_rear[], g_lava_fall_strip_front[], g_lava_fall_uvs_front[];
extern void lava_fall_update(void);
extern float math_sin_turns(float), math_floor(float);
extern void palette_shift_from_color(int y, int height, float shade, int mode);

#define IMAGES_BANK 18
#define FRAMES_COUNT 16
#define FRAMES_CELL_WIDTH 32
#define FRAMES_CELL_HEIGHT 64
#define FRAMES_COLUMNS 4
#define FRAMES_SHEET_WIDTH 128
#define FRAMES_SHEET_HEIGHT 256
#define LAVA_FALL_HEIGHT 0.6f
#define LAVA_FALL_PVR_ISP_WORD 0xcb800000
#define LAVA_FALL_PVR_TSP_WORD 0x8451a0c0
#define SCALE_Y 0.75f
#define SCALE_Y_OFFSET 0.75f
#define PHASE_RANGE 0.0004882962f

/* Sets up the two sheets of falling lava; returns the end of the memory used. */
int lava_fall_create(int base, int file)
{
    Skin image;
    void *frames;
    int i, j, end;
    int first;
    Skin *images;

    images = &image;
    first = g_match.variant + (g_match.stage_base_index > 10);

    texture_load_pal4(archive_get_entry(file, 3), first, IMAGES_BANK, images, g_work_ram->table);
    end = texture_create_uv_grid(&frames, base, FRAMES_COUNT, FRAMES_CELL_WIDTH, FRAMES_CELL_HEIGHT,
                                 0, 0, FRAMES_COLUMNS, FRAMES_SHEET_WIDTH, FRAMES_SHEET_HEIGHT, 0,
                                 0, 0);
    for (i = 0; i < 2; i++) {
        Task *task = task_create(SC_TASK_KIND_MESH, 1, lava_fall_update, k_task_name_lava_fall);
        Glow *glow = (Glow *)(task + 1);
        Vec4 *p, *points;
        glow->height = LAVA_FALL_HEIGHT;
        p = g_stage_position_list + i * 14;
        points = p;
        task->x = (points[0].x + points[1].x) * 0.5f;
        task->y = (points[0].y + points[1].y) * 0.5f;
        task->z = (points[0].z + points[1].z) * 0.5f;
        task->w = 1.0f;
        for (j = 14; j > 0; j--) {
            p->x -= task->x;
            p->y -= task->y;
            p->z -= task->z;
            p->w = 1.0f;
            p++;
        }
        glow->draw = &glow->ta0;
        glow->ta0 = SC_PVR_TA_POLYGON_GOURAUD;
        glow->ta1 = LAVA_FALL_PVR_ISP_WORD;
        glow->ta2 = images->image->format | LAVA_FALL_PVR_TSP_WORD;
        glow->ta3 = images->second;
        glow->count = 14;
        glow->ta_list = 2;
        glow->color_mode = 1;
        glow->strip_flags = 2;
        glow->points = points;
        glow->order = g_lava_fall_vertex_colors;
        glow->frames = frames;
        if (!first) {
            glow->shades = g_lava_fall_uvs_rear;
            glow->coords = g_lava_fall_strip_rear;
            glow->scale.y = SCALE_Y;
            glow->rate = 0.5f;
        } else {
            glow->shades = g_lava_fall_uvs_front;
            glow->coords = g_lava_fall_strip_front;
            glow->scale.y = 1.0f;
            glow->rate = 0.433f;
            glow->flicker = 1;
            glow->time = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
        }
        glow->depth_scale = g_stage_effect_depth;
        glow->scale.z = 1.0f;
        glow->scale.x = 1.0f;
        glow->scale.y = !first ? SCALE_Y_OFFSET : 1.0f;
        glow->phase = (rand() & SC_RAND_MAX) * PHASE_RANGE;
        glow->a = rand_lfsr_unit();
        glow->b = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
    }
    return end;
}

#define SHADE_KEEP (-0.15f)
#define SHADE_STEP 0.13f
#define CUT_SWAY 1.05f
#define GAS_PALETTE_BLINK_HEIGHT 6
#define GAS_PALETTE_BLINK_PALETTE_START 384
#define PALETTE_SHIFT_COLOR 8

/* Darkens the strip at the bottom in two slow waves. */
void gas_palette_blink(void)
{
    Dim *dim = g_task_current_work;
    float a, shade;
    int height, cut;
    a = dim->high;
    a += (rand() & SC_RAND_MAX) * 7.0192562e-7f + 0.0f;
    a -= math_floor(a);
    dim->high = a;
    shade = math_sin_turns(a) + 1.0f;
    shade *= SHADE_KEEP;
    shade += SHADE_STEP;
    a = dim->low;
    a -= rand_lfsr_unit() * 0.01f;
    a -= math_floor(a);
    dim->low = a;
    cut = (math_sin_turns(a) + 1.0f) * CUT_SWAY;
    height = GAS_PALETTE_BLINK_HEIGHT;
    height -= cut;
    palette_shift_from_color(GAS_PALETTE_BLINK_PALETTE_START, height, shade, PALETTE_SHIFT_COLOR);
    g_palette_dirty_banks |= 0x1000;
}

typedef struct {
    int ta0, ta1, ta2, ta3, color, unk_14;
} Packet;
typedef struct {
    int unk_00[2];
    float life; /* 0x08 */
    int unk_0C[5];
    float width, height, sx, sy, sz; /* 0x20 */
    unsigned char mode, reload_view, on_ground, turn; /* 0x34 */
    short wide_uvs, frame;
    Packet *draw; /* 0x3C */
    int points;
    int ta0, ta1, ta2, ta3; /* 0x44 */
    unsigned char blue, green, red, alpha;
    int offset_color, unk_5C, unk_60;
    Vec4 at; /* 0x64 */
    Vec4 from; /* 0x74 */
    int flags; /* 0x84 */
    float time, rate, a, b, c; /* 0x88 */
} Flame;
extern Task *g_task_current;
extern char k_task_name_gas_flame;
extern int archive_get_entry(int file, int index), rand_lfsr(void), rand(void);
extern float rand_lfsr_unit(void), math_floor(float), math_sin_turns(float),
    math_get_last_cos(void);

#define HIGH_SWAY 0.1f
#define HIGH_MIDDLE 0.9f
#define GAS_FLAME_TIME_STEP_RANGE 0.04f
#define TIME_WRAP 32.0f
#define GAS_FLAME_SHADE 255.0f
#define Z_GROWTH 100.0f
#define SHADE_KEEP_SWAY 0.1f
#define SHADE_KEEP_MIDDLE 0.9f
#define SHADE_SWAY 0.444f
#define Z_SCALE 100.0f

/* A flame that flickers and sways. */
void gas_flame_update(void)
{
    Task *task = g_task_current;
    float z;
    float time;
    float high;
    float shade;
    Flame *f = (Flame *)g_task_current_work;
    unsigned n;
    int blink;
    if (f->life < 0.0f)
        if (rand() < 1023)
            f->turn = rand_lfsr() & 1;
    f->turn = 0;
    z = f->a;
    z += (rand() & SC_RAND_MAX) * 0.0000021362953f;
    z -= math_floor(z);
    f->a = z;
    high = HIGH_SWAY * math_sin_turns(z) + HIGH_MIDDLE;
    time = f->time;
    time += f->rate * high + rand_lfsr_unit() * GAS_FLAME_TIME_STEP_RANGE;
    z = time;
    n = (unsigned)time;
    if (n >= 32) {
        time -= TIME_WRAP;
        n = 0;
        f->turn ^= 1;
    }
    f->frame = n;
    f->time = time;
    shade = GAS_FLAME_SHADE;
    z *= Z_GROWTH;
    z -= math_floor(z);
    shade *= SHADE_KEEP_SWAY * math_sin_turns(z) + SHADE_KEEP_MIDDLE;
    shade *= high;
    f->alpha = (int)shade;
    f->sx = high;
    high = 1.0f - high;
    f->sy = 1.0f - high * high;
    z = f->c;
    z -= (rand() & SC_RAND_MAX) * 0.0000021362953f;
    z -= math_floor(z);
    f->c = z;
    shade = (math_sin_turns(z) + 1.0f) * SHADE_SWAY;
    z = shade * Z_SCALE;
    z -= math_floor(z);
    blink = z < 0.5f;
    z = f->b;
    z += rand_lfsr_unit() * 0.03f;
    z -= math_floor(z);
    f->b = z;
    high = math_sin_turns(z);
    z = math_get_last_cos();
    high *= shade;
    z *= shade;
    task->x = f->at.x + high;
    task->z = f->at.z + z;
    high += z;
    task->y = f->at.y + 0.5f * high;
    f->ta2 = (!blink ? 0 : 0x2000) | f->flags;
}

#define IMAGE_BANK 19
#define POINTS_COUNT 32
#define POINTS_CELL_WIDTH 64
#define POINTS_CELL_HEIGHT 32
#define POINTS_COLUMNS 4
#define POINTS_SHEET_WIDTH 256
#define POINTS_SHEET_HEIGHT 256
#define WIDTH 7592.1744f
#define GAS_FLAMES_HEIGHT 4099.5894f
#define GAS_FLAMES_COLOR 0xff556d87
#define TIME_RANGE 0.0009765924f

/* Lights `count` flames from the place `first` on, and three between them. */
int gas_flames_create(int file, int base, int first, int count)
{
    Skin image;
    int points;
    Vec4 middle;
    Vec4 *place = g_stage_position_list + first, *pair;
    texture_load_pal4(archive_get_entry(file, 4), 1, IMAGE_BANK, &image, g_work_ram->table);
    base = texture_create_uv_grid(&points, base, POINTS_COUNT, POINTS_CELL_WIDTH,
                                  POINTS_CELL_HEIGHT, 0, 0, POINTS_COLUMNS, POINTS_SHEET_WIDTH,
                                  POINTS_SHEET_HEIGHT, 0, 0, 0);
    pair = place;
    first += rand();
    while (count-- > -4) {
        Task *task =
            task_create(SC_TASK_KIND_SPRITE_FACING, 1, gas_flame_update, &k_task_name_gas_flame);
        Flame *f = (Flame *)(task + 1);
        if (count >= 0) {
            f->from = *place;
            f->at = *place;
        } else {
            middle.x = (pair[0].x + pair[1].x) * 0.5f;
            middle.y = (pair[0].y + pair[1].y) * 0.5f;
            middle.z = (pair[0].z + pair[1].z) * 0.5f;
            middle.w = 1.0f;
            f->from = middle;
            f->at = middle;
            pair++;
            if (count == -2)
                pair++;
        }
        task->x = place->x;
        task->y = place->y;
        task->z = place->z;
        place = place + 1;
        task->w = 1.0f;
        f->width = WIDTH;
        f->height = GAS_FLAMES_HEIGHT;
        f->sx = 1.0f;
        f->sy = 1.0f;
        f->sz = g_stage_effect_depth * 1.13f;
        f->mode = 2;
        f->reload_view = 0;
        f->turn = (char)first & 1;
        first--;
        f->draw = (Packet *)&f->ta0;
        f->points = points;
        f->ta0 = SC_PVR_TA_SPRITE_OFFSET;
        f->ta1 = SC_PVR_ISP_SPRITE_OFFSET;
        f->ta2 = f->flags = image.image->format | SC_PVR_TSP_ADD_UNSMOOTHED;
        f->ta3 = image.second;
        *(unsigned *)&f->blue = GAS_FLAMES_COLOR;
        f->offset_color = 0;
        f->time = (rand() & SC_RAND_MAX) * TIME_RANGE;
        f->rate = 0.55f + rand_lfsr_unit() * 0.2f;
        f->a = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
        f->b = rand_lfsr_unit();
        f->c = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
    }
    return base;
}

typedef struct {
    short v00, unk_02[22], v2E;
} Shade;
typedef struct {
    int step, count;
    float phase, sway;
    char unk_10[16];
    float slow;
    Shade *from0, *to0, *from1, *to1;
} Light;
extern int rand(void);
extern float rand_lfsr_unit(void), math_floor(float), math_sin_turns(float), math_cos_turns(float);

#define FAR_SWAY 0.19f
#define FAR_MIDDLE 0.9f
#define NEAR_SWAY 0.61f
#define NEAR_MIDDLE 0.8f

/* Sways the light and the shade of a stage out of step with one another. */
void gas_light_blur_update(void)
{
    Light *p = g_task_current_work;
    float a = p->phase, b = p->sway, c, near, far;
    Shade *from, *to;
    int n;
    a += rand_lfsr_unit() * 0.018798829f + 0.018798829f;
    b += rand_lfsr_unit() * 0.026123047f + 0.004150391f;
    a -= math_floor(a);
    b -= math_floor(b);
    p->phase = a;
    p->sway = b;
    c = p->slow;
    c -= (float)(rand() & SC_RAND_MAX) * 7.0192563e-07f;
    c -= math_floor(c);
    p->slow = c;
    far = math_cos_turns(c) * FAR_SWAY + FAR_MIDDLE;
    near = math_cos_turns(c) * NEAR_SWAY + NEAR_MIDDLE;
    from = p->from1;
    to = p->to1;
    n = (int)(math_sin_turns(a) * 89.0f);
    to->v2E = (short)((float)from->v2E * near);
    to->v00 = from->v00 + n;
    from = p->from0;
    to = p->to0;
    n = (int)(math_sin_turns(b) * 19.0f);
    to->v2E = (short)((float)from->v2E * far);
    to->v00 = from->v00 + n;
}

typedef struct {
    int step, count;
    char unk_08[28];
    PaletteHalf *from0, *to0, *from1, *to1;
} BlurLight;
extern char k_task_name_gas_light_blur[];
extern void gas_light_blur_update(void), task_run_all(void);
extern int syTmrGenGetCount(void), rand_lfsr(void), rand(void);

/* Starts the task that follows both fighters. */
int gas_light_blur_create(int arg)
{
    Task *task =
        task_create(SC_TASK_KIND_NO_DRAW, 1, gas_light_blur_update, k_task_name_gas_light_blur);
    BlurLight *p = (BlurLight *)(task + 1);
    Pose *pose = g_match.pose;
    p->step = 0;
    p->count = 1;
    p->from0 = &pose->half[1];
    p->to0 = &g_match.half[1];
    p->from1 = &pose->half[0];
    p->to1 = &g_match.half[0];
    return arg;
}

/* Runs both random sources on by a number of steps nobody can foresee. */
void stage_palgaea_shrine_update(void)
{
    int n;
    task_run_all();
    for (n = syTmrGenGetCount() & SC_ROLL_64; n > 0; n--) {
        rand_lfsr();
        rand();
    }
}

void stage_object_noop_update(void)
{
}

typedef struct {
    char unk_00[8];
    struct {
        Vec4 x, y, z, t;
    } m;
    char unk_48[12];
    Vec3 turn;
    char unk_60[20];
    float phase;
} Swing;
extern float rand_lfsr_unit(void), math_floor(float), math_sin_turns(float);
extern void math_mtx_rot_zyx(void *, float, float, float);

/* Turns a model and lets its second axis breathe. */
void stage_object_scale_y_pulse(void)
{
    Swing *swing = g_task_current_work;
    float a = swing->phase;
    a += rand_lfsr_unit() * 0.035f + 0.00765f;
    a -= math_floor(a);
    swing->phase = a;
    a = math_sin_turns(a) * 0.025f + 1.0f;
    math_mtx_rot_zyx(&swing->m, swing->turn.x, swing->turn.y, swing->turn.z);
    swing->m.y.x *= a;
    swing->m.y.y *= a;
    swing->m.y.z *= a;
}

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
    Block look; /* 0x10 */
    Place place; /* 0x30 */
    Table *table; /* 0x70 */
    int angle; /* 0x74 */
    int unk_78;
    int most; /* 0x7C */
} Shower;
typedef struct {
    int unk_00[8];
    float sx, sy, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    short frame;
    Block *draw; /* 0x3C */
    int image;
    Block look; /* 0x44 */
    float *ground, time, rate, sway; /* 0x64 */
} Drop;
extern Task *g_task_current;
extern int g_task_paused, g_stage_id;
extern float g_stage_effect_depth, g_camera_sway_pitch;
extern char k_task_name_gas_puff[], g_ground_view_matrix[], g_vec4_origin[];
extern void gas_puff_update(void);
extern int rand_lfsr(void);
extern float math_sin_angle16(int);
extern void math_mtx_rot_zyx(void *, float, float, float), render_set_ground_matrix(void *);
extern int math_load_matrix_and_translate(char *, char *);

extern int gas_flames_create(int, int, int, int);
extern void gas_palette_blink(void);
extern unsigned gas_puff_spawner_create(); /* called without a prototype */
extern void texture_free_stage_pages(void), wind_init_random_gusts(void), task_destroy(Task *, int);
extern int task_pool_init(int, int), stage_objects_create(int, char *), lava_light_blur_create(int),
    lava_burst_spawner_create(int, int, int, char *);
extern int lava_bubble_spawner_create(int, int, int, char **);
extern int water_create(int, int, int, float, float, float, float, float, float, int, int);
extern char g_stage_palgaea_shrine_objects[], k_task_name_gas_palette_blink[];
extern float math_get_last_cos(void), math_hypot_2d(float, float);
#define RANDOM() ((rand() & 0x7fff) * 0.00003051851f)

#define TASK_POOL_SIZE 170
#define WATER_FIRST_TEXTURE 70
#define WATER_FRAMES 16
#define GAS_FLAMES_FIRST 29
#define GAS_FLAMES_COUNT 6

/* Sets the stage up; returns the end of the memory used. */
int stage_palgaea_shrine_setup(int base, register int file)
{
    register int end;
    int model;
    float zero, s, c;
    Task *task;
    float *w;
    char *out, *place;

    texture_free_stage_pages();
    wind_init_random_gusts();
    end =
        stage_objects_create(task_pool_init(base, TASK_POOL_SIZE), g_stage_palgaea_shrine_objects);
    zero = 0.0f;
    if (g_match.variant != 0 || g_match.stage_id == SC_STAGE_KUNPAETKU_SHRINE ||
        g_match.stage_id == SC_STAGE_KUNPAETKU_SHRINE_2) {
        s = -0.00017320508f;
        c = -0.00014142136f;
        model = water_create(archive_get_entry(file, 0), WATER_FIRST_TEXTURE, WATER_FRAMES, s, c,
                             0.45f, 0.15f, 0.004f, zero, SC_PVR_BLEND_OPAQUE, 0);
        base = gas_flames_create(file, end, GAS_FLAMES_FIRST, GAS_FLAMES_COUNT);
        base = lava_fall_create(base, file);
        base = gas_puff_spawner_create(base, file, model, &out);
        base = gas_light_blur_create(base);
        task =
            task_create(SC_TASK_KIND_NO_DRAW, 1, gas_palette_blink, k_task_name_gas_palette_blink);
        w = (float *)(task + 1);
        w[0] = RANDOM();
        w[1] = RANDOM();
        return base;
    }
    base = lava_light_blur_create(end);
    s = 0.0009f;
    model = water_create(archive_get_entry(file, 0), WATER_FIRST_TEXTURE, WATER_FRAMES, s, zero,
                         0.4f, 0.2f, 0.002f, 1.0f, 0x20008000, 0);
    base = lava_bubble_spawner_create(base, file, model, &place);
    base = lava_burst_spawner_create(base, file, model, place);
    return lava_fall_create(base, file);
}

/* The height a puff of gas starts from: the ground less the hills. */
float gas_puff_get_ground_y(Task *task, Drop *drop)
{
    return *drop->ground - math_hypot_2d(task->x, task->z) * 0.01f + -3.0f;
}

typedef struct {
    char unk_00[252];
    volatile int way;
} DropTask;

#define TIME_END 32.0f
#define TIME_LEAST 4.9499995f
#define WIDTH_STEP 4.9199996f
#define HEIGHT_STEP 0.008f
#define TASK_Y_STEP 0.0012999999f
#define STRETCH_X_RANGE 1.2207403e-06f
#define STRETCH_X_LEAST 0.98f
#define STRETCH_Y_RANGE 1.2207403e-06f
#define STRETCH_Y_LEAST 0.98f
#define TURN_LIMIT 0.0117647052f
#define SHADE_SCALE 17000.0f
#define SHADE_LEAST 12.0f
#define GAS_PUFF_SHADE 200.0f
#define SHADE_KEEP_SCALE 0.104166672f
#define TURN_STEP 0.005f
#define TURN 0.004f

/* One puff of gas: it swells up near the ground, spreads and fades. */
void gas_puff_update(void)
{
    Task *task = g_task_current;
    Drop *puff = g_task_current_work;
    float time = puff->time;
    float turn, shade, sine, cosine;
    int frame, odd;
    if (time >= TIME_END) {
    gone: /* SHC regalloc barrier */
        task_destroy(task, 0);
        return;
    }
    if (time < 1.0f) {
        time += (puff->rate + rand_lfsr_unit() * 0.05f) * 0.2f;
        puff->stretch_y = time;
        puff->stretch_x = time;
        task->y = gas_puff_get_ground_y(task, puff);
    } else {
        time += puff->rate + rand_lfsr_unit() * 0.05f;
        if (time < TIME_LEAST) {
            puff->rate *= 1.1f;
            task->y = gas_puff_get_ground_y(task, puff);
        } else if (time > 16.5f) {
            puff->rate *= (rand() & SC_RAND_MAX) * 6.1037014e-07f + 0.93f;
            puff->sx += WIDTH_STEP;
            puff->sy += HEIGHT_STEP;
            task->y += TASK_Y_STEP;
        } else {
            task->y = gas_puff_get_ground_y(task, puff);
        }
    }
    frame = time;
    puff->frame = frame;
    puff->time = time;
    turn = *(float *)&puff->unk_00[2];
    if (turn > 0.0f) {
        if (time > 1.0f) {
            puff->stretch_x = (rand() & SC_RAND_MAX) * STRETCH_X_RANGE + STRETCH_X_LEAST;
            puff->stretch_y = (rand() & SC_RAND_MAX) * STRETCH_Y_RANGE + STRETCH_Y_LEAST;
        }
    } else {
        turn = -turn;
    }
    if (turn < TURN_LIMIT) {
        shade = turn * SHADE_SCALE;
        if (shade < SHADE_LEAST)
            shade = SHADE_LEAST;
    } else {
        shade = GAS_PUFF_SHADE;
    }
    if (time > 23.1f)
        shade *= (32.0f - time) * SHADE_KEEP_SCALE;
    ((char *)puff)[0x57] = (int)(shade + 1.0f);
    turn = puff->sway;
    odd = ((DropTask *)task)->way & 1;
    if (odd)
        turn += TURN_STEP;
    else
        turn -= TURN_STEP;
    puff->sway = turn;
    sine = math_sin_turns(turn);
    cosine = math_get_last_cos();
    turn = TURN;
    task->x += turn * sine;
    task->z += turn * cosine;
}

#define X_OFFSET (-150.0f)
#define X_RANGE 300.0f
#define Z_OFFSET (-150.0f)
#define Z_RANGE 0.009155553f
#define SIZE_RANGE 0.009155553f
#define SIZE_LEAST 1300.0f
#define WIDTH_SCALE 0.615f
#define HEIGHT_RANGE 0.1f
#define HEIGHT_SCALE 0.615f
#define ANGLE_STEP_LEAST 50
#define PITCH_SWAY 0.0021f
#define ROLL_SWAY 0.00045f
#define YAW_SWAY 0.0023f

/* Puffs of gas around the middle of the stage; the whole of it sways. */
void gas_puff_spawner_update(void)
{
    Task *task = g_task_current;
    Shower *shower = g_task_current_work;
    if (!g_task_paused && task->children < shower->most) {
        Task *puff_task =
            task_create(SC_TASK_KIND_SPRITE_FACING, 1, gas_puff_update, k_task_name_gas_puff);
        if (puff_task) {
            Drop *puff = (Drop *)(puff_task + 1);
            float x, z, size;
            for (;;) {
                x = X_OFFSET + rand_lfsr_unit() * X_RANGE;
                z = Z_OFFSET + (rand() & SC_RAND_MAX) * Z_RANGE;
                if (!(x * x + z * z < 225.0f))
                    break;
            }
            puff_task->x = x;
            puff_task->z = z;
            puff_task->w = 1.0f;
            puff->ground = shower->table->ground;
            puff->time = 0.0f;
            puff->rate = rand_lfsr_unit() * 0.15f + 0.2f;
            size = (rand() & SC_RAND_MAX) * SIZE_RANGE + SIZE_LEAST;
            puff->sx = size * WIDTH_SCALE;
            puff->sy = size * (rand_lfsr_unit() * HEIGHT_RANGE + 1.0f) * HEIGHT_SCALE;
            puff->stretch_y = 1.0f;
            puff->stretch_x = 1.0f;
            puff->depth_scale = g_stage_effect_depth;
            puff->kind = 2;
            puff->reload_view = 0;
            puff->on_ground = 1;
            puff->turn = rand() & 1;
            puff->wide_uvs = 0;
            puff->frame = 0;
            puff->draw = &puff->look;
            puff->image = shower->image;
            puff->sway = (rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT;
            puff->look = shower->look;
        }
    }
    if (g_stage_id != SC_STAGE_KUNPAETKU_SHRINE_2) {
        Place *place = &shower->place;
        float pitch, roll, yaw;
        if (!g_task_paused) {
            task->sway_angle_a += rand_lfsr() & SC_ROLL_8;
            task->sway_angle_b += rand_lfsr() & SC_ROLL_128;
            shower->angle += (rand() & SC_ROLL_8) + ANGLE_STEP_LEAST;
        }
        place->at.x = 0.0f;
        place->at.z = 0.0f;
        place->at.y = -0.5f;
        pitch = math_sin_angle16(task->sway_angle_b) * PITCH_SWAY;
        roll = math_sin_angle16(task->sway_angle_a) * ROLL_SWAY;
        {
            int k = task->sway_angle_b;
            k -= task->sway_angle_a;
            yaw = math_sin_angle16(k) * YAW_SWAY;
        }
        math_mtx_rot_zyx(place, pitch, yaw, roll);
        render_set_ground_matrix(place);
        g_camera_sway_pitch = -(pitch * 0.68f);
    }
    math_load_matrix_and_translate(g_ground_view_matrix, g_vec4_origin);
}

typedef struct {
    char unk_00[48];
    unsigned address;
} Texture;
typedef struct {
    Texture *texture;
    unsigned mode;
} MistSkin;
typedef struct {
    unsigned parameter, isp, tsp, texture;
} MistPacket;
extern Game *g_work_ram;
extern int archive_get_entry(int, int);
typedef struct {
    int kind;
    MistSkin skin;
    unsigned table;
    MistPacket head;
    unsigned color;
    char unk_24[12];
    char out[64];
    int model;
    char unk_74[8];
    int fade;
} Mist;
extern char k_task_name_gas_puff_spawner[];
extern void gas_puff_spawner_update(void),
    palette_shift_from_color(int y, int height, float shade, int mode);
extern float stage_get_effect_load(void);

#define SKIN_BANK 16
#define GAS_PUFF_SPAWNER_PALETTE_START 256
#define PALETTE_COLORS 16
#define PALETTE_SHIFT_LEVEL 0.11f
#define COLOR 0xcce8ffcf
#define TABLE_COUNT 32
#define TABLE_CELL_WIDTH 64
#define TABLE_CELL_HEIGHT 64
#define TABLE_COLUMNS 4
#define TABLE_SHEET_WIDTH 256
#define TABLE_SHEET_HEIGHT 512

/* Starts the gas over the ground; returns the end of the space it takes at `base`. */
unsigned gas_puff_spawner_create(unsigned base, int file, int model, char **out)
{
    Task *task = task_create(SC_TASK_KIND_PRIMITIVES, 1, gas_puff_spawner_update,
                             k_task_name_gas_puff_spawner);
    unsigned end;
    MistSkin *skin;
    Mist *mist = (Mist *)(task + 1);
    mist->kind = 2;
    mist->model = model;
    mist->fade = (int)((1.0f - 0.15f * stage_get_effect_load()) * 100.0f);
    *out = mist->out;
    skin = &mist->skin;
    texture_load_pal4(archive_get_entry(file, 1), 1, SKIN_BANK, (Skin *)skin, g_work_ram->table);
    palette_shift_from_color(GAS_PUFF_SPAWNER_PALETTE_START, PALETTE_COLORS, PALETTE_SHIFT_LEVEL,
                             1);
    mist->head.parameter = SC_PVR_TA_SPRITE_OFFSET;
    mist->head.isp = SC_PVR_ISP_SPRITE_OFFSET;
    mist->head.tsp = SC_PVR_TSP_ADD | skin->texture->address;
    mist->head.texture = skin->mode;
    mist->color = COLOR;
    end =
        texture_create_uv_grid(&mist->table, base, TABLE_COUNT, TABLE_CELL_WIDTH, TABLE_CELL_HEIGHT,
                               0, 0, TABLE_COLUMNS, TABLE_SHEET_WIDTH, TABLE_SHEET_HEIGHT, 0, 0, 0);
    return end;
}
