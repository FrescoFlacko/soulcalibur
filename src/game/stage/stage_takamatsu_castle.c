/* @unit 8c083ae0-8c086140 @fill NOP:00 -round=zero -speed */
/* Sets up Takamatsu Castle and its siege: gunners, cannon shells and archers with burning arrows. */
#include "game/stage_task.h"
#include "game/sc_gameplay_defs.h"
struct ImagePair_s;
struct BoatOwners_s;


typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    int unk_00[12];
    int format;
} Texture;
typedef struct {
    Texture *texture;
    int address;
} Image;
typedef struct {
    Task *task;
} Owner;
typedef struct {
    Owner *entry[1];
} Owners;
typedef struct {
    int unk_00[4];
} Spec;
typedef struct {
    int unk_00[6];
} Shape;
typedef struct FireSpread_s {
    float pitch, yaw, reach;
    float reach_more, pitch_more, yaw_more;
} FireSpread;

typedef struct {
    int unk_000[3];
    short ta_list;
    char rotation_mode, fade_ease;
    char point_count, own_uvs, own_points, shadow_alpha;
    void *header; /* 0x14 */
    int color;
    int offset_color;
    int unk_020[4];
    Vec4 *corner; /* 0x30 */
    int unk_034;
    float depth_scale;
    int unk_03C[15];
    unsigned int parameter; /* polygon header */
    unsigned int isp;
    unsigned int tsp;
    unsigned int texture;
    int unk_088[4];
    float size;
    float phase_a;
    float phase_b;
    float phase_c;
} Effect;

extern Task *g_task_current;
extern int g_task_prewarming;
extern Vec4 *g_stage_position_list;
extern float g_stage_effect_depth;
extern short g_stage_object_count;
typedef struct {
    char unk_000000[0x17AFE0];
    char area[32];
} Memory;
extern Memory *g_work_ram;
extern char k_task_name_boat_shadow[], k_task_name_boat_group[], g_stage_takamatsu_castle_boats[];
extern Spec g_archer_positions[];
extern char g_gunner_position_a[], g_gunner_position_b[];
extern char g_gunner_timing_a[], g_gunner_timing_b[];
extern Shape g_archer_timings[];
extern unsigned int g_takamatsu_castle_source_palette[];

extern int rand(void);
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
extern int archive_get_entry(int file, int part);
extern int stage_objects_create(int memory, char *name);
extern void texture_load_pal4(int data, int count, int kind, Image *image, char *memory);
extern void task_run_all(void);
extern Task *task_create(int group, int priority, void (*update)(void), char *name);
extern int task_reserve_model_list(int count, int size);
extern void boat_group_task(void);
extern void boat_shadow_update(void);
extern void texture_free_stage_pages(void);
extern void wind_init_diagonal(void);
extern float stage_get_effect_load(void);
extern int task_pool_init(int memory, unsigned int count);
extern int texture_create_uv_grid(unsigned int *out, int memory, int count, int a, int b, int c,
                                  int d, int e, int w, int h, int x, int y, int both);
void gunner_create(Vec4 *place, void *images, void *owners, int index, float rest, void *spread,
                   char *look);
void archer_create(void *owner, register void *surfaces, void *table, register int index,
                   float scale, void *shape, int look, int look2);
extern float math_sin_turns(float);
extern float math_get_last_cos(void);
extern void water_create(int, int, int, float, float, float, float, float, float, int, int);
extern void palette_load(unsigned short *, int, int, int);

#define POINT_COUNT 4
#define BOAT_SHADOWS_COLOR 0xFF666666
#define PVR_TSP_WORD 0xC91A0C0
#define DEPTH_FACTOR 1.05f

void boat_shadows_create(float size, Owner **owner, Image *image)
{
    float x;
    Vec4 *centre;
    unsigned int j;
    Vec4 *corner;
    Image *source;
    Owner *one;
    float z;
    Effect *work;
    Task *next;
    int i;
    float y;
    corner = g_stage_position_list;

    for (i = 0; 5 > i; i++) {
        one = ((Owners *)owner)->entry[i];
        g_task_current = one->task;
        next = task_create(SC_TASK_KIND_FACE, 1, boat_shadow_update, k_task_name_boat_shadow);
        next->callbacks[1] = (int)boat_shadow_update;
        work = (Effect *)(1 + next);
        work->ta_list = 2;
        work->point_count = POINT_COUNT;
        work->own_uvs = 0;
        work->rotation_mode = 0;
        work->own_points = 1;
        work->header = &work->parameter;
        work->color = BOAT_SHADOWS_COLOR;
        work->offset_color = 0;
        source = i == 0 || 2 == i ? &image[6] : &image[5];
        work->parameter = SC_PVR_TA_POLYGON;
        work->isp = SC_PVR_ISP_SPRITE;
        work->tsp = PVR_TSP_WORD | source->texture->format;
        work->texture = source->address;
        work->size = size;
        work->phase_a = RANDOM(1.0f);
        work->phase_b = RANDOM(1.0f);
        work->phase_c = RANDOM(1.0f);
        centre = corner + 4;
        x = centre->x;
        centre = corner;
        corner++;
        x = centre->x;
        y = centre->y;
        z = centre->z;
        work->corner = corner;
        next->pos.x = x;
        next->pos.y = y;
        next->pos.z = z;
        next->pos_w = 1.0f;
        for (j = 0; 4 > j; j++) {
            corner->x -= x;
            corner->y -= y;
            corner->z -= z;
            corner->w = 1.0f;
            corner++;
        }
        if (0)
            next->pos.x = x; /* SHC regalloc barrier */
        work->depth_scale = g_stage_effect_depth * DEPTH_FACTOR;
    }
}

#define IMAGE_BANK 23
#define BOATS_WINTER_BOAT_SHADOWS_SIZE 24.0f

int boats_create_winter(int memory, int file)
{
    Task *task;
    void *work;
    Image image[8];
    Owner **owner;
    register int i;

    for (i = 5; i < 7; i++)
        texture_load_pal4(archive_get_entry(file, i), 1, IMAGE_BANK, &image[i], g_work_ram->area);
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, boat_group_task, k_task_name_boat_group);
    work = task + 1;
    owner = work;
    g_task_current = task;
    memory = stage_objects_create(memory, g_stage_takamatsu_castle_boats);
    memory = task_reserve_model_list(2 * g_stage_object_count, memory);
    g_task_prewarming = 1;
    task_run_all();
    g_task_prewarming = 0;
    boat_shadows_create(BOATS_WINTER_BOAT_SHADOWS_SIZE, owner, image);
    g_task_current = 0;
    return memory;
}

/* The palette of the winter boats: the picture in shades of grey. */
#define OPAQUE_BIT 0x8000
#define COLOR_5_BITS 31
#define RED_SHIFT 10
#define GREEN_SHIFT 5
#define GREY_LEVELS 31.0f

#define KIND_LIMIT 24
#define TAKAMATSU_CASTLE_BOAT_SHADOWS_SIZE 72.0f
#define WIDE_FRAMES_COUNT 32
#define WIDE_FRAMES_CELL_WIDTH 64
#define WIDE_FRAMES_CELL_HEIGHT 64
#define WIDE_FRAMES_COLUMNS 4
#define WIDE_FRAMES_SHEET_WIDTH 256
#define WIDE_FRAMES_SHEET_HEIGHT 512
#define SMALL_FRAMES_COUNT 4
#define SMALL_FRAMES_CELL_WIDTH 20
#define SMALL_FRAMES_CELL_HEIGHT 16
#define SMALL_FRAMES_RIGHT 4
#define SMALL_FRAMES_SHEET_WIDTH 64
#define SMALL_FRAMES_SHEET_HEIGHT 64
#define GUNNER_REST 120.0f
#define WATER_FIRST_TEXTURE 70
#define WATER_FRAMES 16
#define WATER_RANGE 0.1f
#define WATER_RATE 0.02f
#define RED_KEEP 0.0152580636f
#define GREEN_KEEP 0.021451611f
#define BLUE_KEEP 0.0075161285f
#define PALETTE_START 0x190
#define PALETTE_COLORS 16

/* Sets up Takamatsu Castle: the boats on the water, two rows of gunners, five archers and the water. The greyscale
 * palette for the smoke is made from the source palette by weighting its three channels equally into RGB. Returns the memory that is
 * still free. */
int stage_takamatsu_castle_setup(int memory, int file)
{
    Task *task;
    Owner **owner;
    Image image[8];
    unsigned short pal[16];
    unsigned int wide_frames, small_frames;
    int i;
    float drift_x, drift_z, unused_t;

    texture_free_stage_pages();
    for (i = 1; i < 7; i++) {
        int kind = i + 18;
        if (kind >= KIND_LIMIT)
            kind = 23;
        texture_load_pal4(archive_get_entry(file, i), 1, kind, &image[i], g_work_ram->area);
    }
    wind_init_diagonal();
    memory = task_pool_init(memory, (unsigned int)(-(stage_get_effect_load() * 25.0f) + 195.0f));
    if (0U) {
        ((volatile int *)image)[0] = 23;
    } /* SHC regalloc barrier */
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, boat_group_task, k_task_name_boat_group);
    owner = (Owner **)(task + 1);
    g_task_current = task;
    memory = stage_objects_create(memory, g_stage_takamatsu_castle_boats);
    memory = task_reserve_model_list(2 * g_stage_object_count, memory);
    g_task_prewarming = 1;
    task_run_all();
    g_task_prewarming = 0;
    boat_shadows_create(TAKAMATSU_CASTLE_BOAT_SHADOWS_SIZE, owner, image);
    g_task_current = 0;
    memory = texture_create_uv_grid(&wide_frames, memory, WIDE_FRAMES_COUNT, WIDE_FRAMES_CELL_WIDTH,
                                    WIDE_FRAMES_CELL_HEIGHT, 0, 0, WIDE_FRAMES_COLUMNS,
                                    WIDE_FRAMES_SHEET_WIDTH, WIDE_FRAMES_SHEET_HEIGHT, 0, 0, 0);
    memory =
        texture_create_uv_grid(&small_frames, memory, SMALL_FRAMES_COUNT, SMALL_FRAMES_CELL_WIDTH,
                               SMALL_FRAMES_CELL_HEIGHT, SMALL_FRAMES_RIGHT, 0, 2,
                               SMALL_FRAMES_SHEET_WIDTH, SMALL_FRAMES_SHEET_HEIGHT, 6, 0, 0);
    gunner_create((Vec4 *)g_gunner_position_a, image, owner, 0, GUNNER_REST, g_gunner_timing_a,
                  (char *)wide_frames);
    gunner_create((Vec4 *)g_gunner_position_b, image, owner, 2, GUNNER_REST, g_gunner_timing_b,
                  (char *)wide_frames);
    archer_create(&g_archer_positions[0], image, owner, 0, 22.0f, &g_archer_timings[0], wide_frames,
                  small_frames);
    archer_create(&g_archer_positions[1], image, owner, 1, 21.0f, &g_archer_timings[1], wide_frames,
                  small_frames);
    archer_create(&g_archer_positions[2], image, owner, 2, 24.0f, &g_archer_timings[2], wide_frames,
                  small_frames);
    archer_create(&g_archer_positions[3], image, owner, 3, 20.0f, &g_archer_timings[3], wide_frames,
                  small_frames);
    archer_create(&g_archer_positions[4], image, owner, 4, 23.0f, &g_archer_timings[4], wide_frames,
                  small_frames);
    archive_get_entry(file, 0);
    drift_x = math_sin_turns(0.1f);
    drift_z = math_get_last_cos();
    drift_x *= 0.0f;
    drift_z *= 0.0f;
    water_create(archive_get_entry(file, 0), WATER_FIRST_TEXTURE, WATER_FRAMES, drift_x, drift_z,
                 0.5f, WATER_RANGE, WATER_RATE, -0.5f, SC_PVR_BLEND_OPAQUE, 0);
    {
        unsigned int *src = g_takamatsu_castle_source_palette;
        unsigned short *dst = pal;
        float red, green, blue;
        for (i = 16; i > 0; i--) {
            unsigned int col = *src++;
            unsigned int opaque = col & OPAQUE_BIT;
            unsigned int grey;
            red = (col >> RED_SHIFT) & COLOR_5_BITS;
            green = (col >> GREEN_SHIFT) & COLOR_5_BITS;
            blue = col & COLOR_5_BITS;
            red *= RED_KEEP;
            green *= GREEN_KEEP;
            blue *= BLUE_KEEP;
            red += green + blue;
            if (red > 1.0f)
                red = 1.0f;
            grey = (unsigned int)(red * GREY_LEVELS);
            *dst++ = (unsigned short)(opaque | (grey << RED_SHIFT) | (grey << GREEN_SHIFT) | grey);
        }
    }
    palette_load(pal, PALETTE_START, PALETTE_COLORS, 0);
    return memory;
}


/* === 8c084560 === */

typedef struct {
    int unk_000;
    int unk_004[7];
    float width;
    float height;
    float stretch_x;
    float stretch_y;
    float depth_scale;
    int ta_list;
    short wide_uvs;
    short frame;
    int unk_03C;
    int uvs;
    int unk_044[2];
    int tsp;
    int texture;
    union {
        unsigned int all;
        unsigned char part[4];
        struct {
            unsigned char blue, green, red, alpha;
        } c;
    } colour; /* 0x54 */
    int unk_058[3];
    Vec3 speed;
    int unk_070;
    float drift_x;
    int unk_078;
    float drift_z;
    int unk_080;
    float time;
    float rate;
} ShellEffect;

typedef struct {
    int unk_00[12], format;
} ShellTexture;
typedef struct {
    int unk_000[16];
    int uvs;
    int unk_044[3];
    ShellTexture *texture;
    int tcw;
} Source;

extern void *g_task_current_work;
extern int g_task_paused;
extern float rand_lfsr_unit(void); /* random, 0 to 1 */
extern float math_hypot_2d(float x, float z);
extern void task_destroy(Task *task, int mode);
#undef RANDOM
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
extern char k_task_name_cannon_shell_trail[];

#define STRETCH_X_STEP 0.003f
#define STRETCH_Y_STEP 0.003f
#define FRAME_STEP_RANGE 0.17f
#define SHADE_WAVE_RATE 0.0125f
#define FULL_ALPHA_F 255.0f

void projectile_water_splash_update(void)
{
    Task *task = g_task_current;
    ShellEffect *work = ((ShellEffect *)g_task_current_work);
    float frame, shade;
    int count;

    work->stretch_x += STRETCH_X_STEP;
    work->stretch_y += STRETCH_Y_STEP;
    frame = work->time;
    frame += work->rate + rand_lfsr_unit() * FRAME_STEP_RANGE;
    count = frame;
    if (count >= 32) {
        task_destroy(task, 0);
        return;
    }
    work->time = frame;
    work->frame = count;
    work->rate *= 0.99f;
    shade = math_sin_turns(0.1f + frame * SHADE_WAVE_RATE);
    if (shade > 1.0f)
        shade = 1.0f;
    work->colour.part[3] = shade * FULL_ALPHA_F;
}

#define WAIT 3
#define ALPHA_LIMIT 4
#define ALPHA_SCALE 0.7f
#define DEPTH_LIMIT 4
#define ALPHA_STEP 48
#define DEPTH_SCALE_KEEP 0.98f

void cannon_shell_trail_update(void)
{
    Task *task = g_task_current;
    ShellEffect *work = ((ShellEffect *)g_task_current_work);
    Task *parent = task->parent;
    Task *next;
    ShellEffect *copy;
    int mode = 2;

    task->id = g_task_paused ? mode : 0;
    task->pos.x = work->speed.x;
    task->pos.y = work->speed.y;
    task->pos.z = work->speed.z;
    work->speed.x = parent->pos.x;
    work->speed.y = parent->pos.y;
    work->speed.z = parent->pos.z;
    if (!task->param) {
        if (parent->id == 1) {
            task->param = 1;
            task->wait = WAIT;
            task->state = mode;
        }
        if (work->colour.part[3] > ALPHA_LIMIT)
            work->colour.part[3] -= 2;
    } else
        work->colour.c.alpha = work->colour.c.alpha * ALPHA_SCALE;
    if (!task->children && task->depth < DEPTH_LIMIT) {
        next = task_create(SC_TASK_KIND_SPRITE_FACING, 1, cannon_shell_trail_update,
                           k_task_name_cannon_shell_trail);
        if (next) {
            copy = (ShellEffect *)(next + 1);
            *copy = *work;
            next->pos_w = 1.0f;
            copy->speed.x = task->pos.x;
            copy->speed.y = task->pos.y;
            copy->speed.z = task->pos.z;
            copy->colour.part[3] -= ALPHA_STEP;
            copy->depth_scale *= DEPTH_SCALE_KEEP;
            next->id = g_task_paused ? mode : 0;
        }
    }
}

#define FLAG_NEAR 0x1000
#define WATER_BELOW (-27.0f)
#define WATER_SLOPE 0.02f
#define SHELL_SPLASH_SIZE 6666.0f
#define SHELL_SPLASH_SIZE_RANGE 1357.0f
#define SHELL_SPLASH_RATE 0.3f
#define SHELL_SPLASH_RATE_RANGE 0.1f
#define ARROW_WATER_SLOPE 0.09f
#define WISP_DRIFT 0.13f
#define WISP_DRIFT_SMALL 0.04f
#define WISP_TASK_ID 4
#define ARROW_FRAMES_FREE 40
#define WISP_CHANCE 6
#define PUFFS 8
#define EXTRA_REST_SHARE 0.3f
#define ALPHA 136
#define WIDTH_SCALE 0.615f
#define HEIGHT_SCALE 0.001f
#define COLOUR 0xFF687860
#define CANNON_SHELL_Y_STEP 0.10616665f
#define DRIFT_X_KEEP 0.9f
#define DRIFT_Z_KEEP 0.9f

void cannon_shell_update(void)
{
    Task *task = g_task_current;
    ShellEffect *work = ((ShellEffect *)g_task_current_work);
    Task *next, *owner;
    ShellEffect *copy;
    Source *source;
    float x, y, z, amount;

    if (!task->frames) {
        next = task_create(SC_TASK_KIND_SPRITE_FACING, 1, cannon_shell_trail_update,
                           k_task_name_cannon_shell_trail);
        if (next) {
            copy = (ShellEffect *)(next + 1);
            *copy = *work;
            next->pos_w = 1.0f;
            copy->speed.x = task->pos.x;
            copy->speed.y = task->pos.y;
            copy->speed.z = task->pos.z;
            copy->colour.part[3] = ALPHA;
            copy->depth_scale *= DEPTH_SCALE_KEEP;
            if (g_task_paused)
                next->id = 2;
            else
                next->id = 0;
        }
    }
    task->frames++;
    if (WATER_BELOW + math_hypot_2d(task->pos.x, task->pos.z) * WATER_SLOPE > task->pos.y) {
        owner = task->parent;
        source = (Source *)(owner + 1);
        amount = SHELL_SPLASH_SIZE + RANDOM(SHELL_SPLASH_SIZE_RANGE);
        task->id = 1;
        task->callbacks[0] = (int)projectile_water_splash_update;
        work->uvs = source->uvs;
        work->width = amount * WIDTH_SCALE;
        work->height = amount * HEIGHT_SCALE;
        work->tsp = source->texture->format;
        work->texture = source->tcw;
        work->colour.all = COLOUR;
        work->rate = SHELL_SPLASH_RATE + RANDOM(SHELL_SPLASH_RATE_RANGE);
        projectile_water_splash_update();
    } else {
        x = work->speed.x;
        y = work->speed.y;
        z = work->speed.z;
        amount = 0.92f + rand_lfsr_unit() * 0.08f;
        task->pos.x += amount * x;
        task->pos.y += amount * y;
        task->pos.z += amount * z;
        x += work->drift_x;
        z += work->drift_z;
        y -= CANNON_SHELL_Y_STEP;
        work->drift_x *= DRIFT_X_KEEP;
        work->drift_z *= DRIFT_Z_KEEP;
        work->speed.x = x;
        work->speed.y = y;
        work->speed.z = z;
    }
}

/* === 8c084a00 === */

typedef struct ArrowTask {
    struct ArrowTask *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int draw;
    Vec4 pos; /* 0x20 */
    int unk_30[4];
} ArrowTask;
typedef struct {
    int unk_00[12], format;
} ArrowTexture;
typedef struct {
    int unk_000[16];
    int uvs;
    int unk_044[3];
    ArrowTexture *texture;
    int tcw;
} ArrowSource;

typedef struct {
    int unk_00[8];
    float sx, sy, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    short frame;
    int *draw; /* 0x3C */
    int image;
    int ta0, ta1, ta2, ta3; /* 0x44 */
    int color, offset_color;
    int unk_5C[10];
    float time, rate; /* 0x84 */
} Splash;
typedef struct {
    float tilt;
    int unk_04;
    float roll; /* 0x08 */
    int unk_0C[3];
    char unk_18, unk_19, unk_1A;
    unsigned char alpha; /* 0x1B */
    int unk_1C[3];
    float near; /* 0x28 */
    int unk_2C[21];
    int flags; /* 0x80 */
    int unk_84[5];
    Vec3 speed; /* 0x98 */
    int unk_A4;
    Vec3 wind; /* 0xA8 */
} ArrowWork;


extern float math_floor(float angle);
extern float math_atan2_turns(float y, float x);

#define POS_X_STEP_SCALE 3.0f
#define POS_Z_STEP_SCALE 3.0f
#define SIZE_RANGE 0.0016785181f
#define SIZE_LEAST 475.0f
#define ARROW_COLOR 0xff1b4927
#define ROLL_SWAY 0.0315f
#define TURN_OFFSET (-0.4f)
#define TURN_SCALE 0.000765f
#define ARROW_Y_STEP 0.0051449985f
#define WIND_X_KEEP 0.99f
#define WIND_Z_KEEP 0.99f
#define ALPHA_WAVE_RATE 10.0f
#define ARROW_ALPHA_SWAY 24.0f
#define ARROW_ALPHA_MIDDLE 220.0f
#define NEAR_LIMIT 50.0f

/* An arrow that flies until it meets the water, where it turns into a splash. */
void arrow_update(void)
{
    ArrowTask *task = ((ArrowTask *)g_task_current);
    ArrowWork *f = ((ArrowWork *)g_task_current_work);

    if (-(math_hypot_2d(task->pos.x, task->pos.z) * ARROW_WATER_SLOPE) + -1.0f > task->pos.y) {
        ArrowSource *from = (ArrowSource *)(task->parent + 1);
        Splash *splash = (Splash *)(task + 1);
        int *p;
        int i;
        float size;

        task->pos.x += f->speed.x * POS_X_STEP_SCALE;
        task->pos.z += f->speed.z * POS_Z_STEP_SCALE;
        p = (int *)splash;
        for (i = 0; i < 8; i++)
            *p++ = 0;
        size = (rand() & SC_RAND_MAX) * SIZE_RANGE + SIZE_LEAST;
        task->id = 1;
        task->run = projectile_water_splash_update;
        task->draw = 0;
        splash->sx = size * WIDTH_SCALE;
        splash->sy = size * HEIGHT_SCALE;
        splash->stretch_x = 1.0f;
        splash->stretch_y = 1.0f;
        splash->depth_scale = 1.0f;
        splash->kind = 2;
        splash->reload_view = 1;
        splash->on_ground = 0;
        splash->turn = rand() & 1;
        splash->wide_uvs = 0;
        splash->fade_ease = 0;
        splash->frame = 0;
        splash->draw = &splash->ta0;
        splash->image = from->uvs;
        splash->ta0 = SC_PVR_TA_SPRITE_STRIPS_2;
        splash->ta1 = SC_PVR_ISP_SPRITE;
        splash->ta2 = from->texture->format;
        splash->ta3 = from->tcw;
        splash->color = ARROW_COLOR;
        splash->offset_color = 0;
        splash->rate = (rand() & SC_RAND_MAX) * 0.0000045777761f + 0.65f;
        splash->time = 0.0f;
    } else {
        float z, y, x;
        float a, k, turn, wx;

    falls: /* SHC regalloc barrier */
        x = f->speed.x;
        y = f->speed.y;
        a = z = f->speed.z;
        a *= 100.0f;
        a -= math_floor(a);
        f->roll = math_sin_turns(a) * ROLL_SWAY;
        k = rand_lfsr_unit() * 0.07f + 0.95f;
        turn = (k + TURN_OFFSET) * TURN_SCALE;
        f->tilt = math_atan2_turns(y, z) + turn;
        task->pos.x += x * k;
        task->pos.y += y * k + turn;
        task->pos.z += z * k;
        wx = f->wind.x;
        z += f->wind.z;
        x += wx;
        y -= ARROW_Y_STEP;
        if (-0.012999999f > wx) {
            f->wind.x *= WIND_X_KEEP;
            f->wind.z *= WIND_Z_KEEP;
        }
        f->speed.x = x;
        f->speed.y = y;
        f->speed.z = z;
        f->alpha =
            (int)(math_sin_turns(y * ALPHA_WAVE_RATE) * ARROW_ALPHA_SWAY + ARROW_ALPHA_MIDDLE);
        if (f->near > NEAR_LIMIT)
            f->flags |= FLAG_NEAR;
        else
            f->flags &= ~FLAG_NEAR;
    }
}

/* === 8c084d80 === */

typedef struct GunnerTask {
    struct GunnerTask *next, *prev, *parent;
    short children, depth; /* 0x0C */
    short id, life; /* 0x10 */
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec3 pos; /* 0x20 */
    float w;
    int unk_30[2];
    unsigned unk_38;
    int seed;
} GunnerTask;

typedef struct {
    int unk_00[12];
    int format;
} GunnerImage;


extern void math_vec3_normalize(Vec4 *v);
extern char k_task_name_cannon_shell[], k_task_name_arrow_flame_wisp[], g_effect_full_uvs[];
extern unsigned g_task_active_count, g_task_capacity;
extern char k_task_name_arrow[], k_task_name_arrow_flame[], k_task_name_gun_smoke[],
    k_task_name_gunner[], g_arrow_points[], g_smoke_images_a[];
extern char g_view_matrix[], g_vec4_origin[];
extern float rand_lcg_unit(void);
extern int texture_get_size_code(int size);
extern void math_load_matrix_and_translate(void *work, void *data);

typedef struct { /* how the caller wants the fire */
    Vec4 *place;
    int unk_04[4];
    FireSpread spread; /* 0x14 */
    GunnerTask *owner; /* 0x2C */
    float rest, time, heat; /* 0x30 */
    float power; /* 0x3C */
    char *look;
    char *look2;
    GunnerImage *image, *image2; /* 0x48 */
    GunnerImage *image3, *image4; /* 0x50 */
    GunnerImage *image5, *image6; /* 0x58 */
    int life; /* 0x60 */
} GunnerWork;
typedef struct {
    int unk_000[8];
    float width, height, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, flip;
    short wide_uvs, frame;
    void *draw; /* 0x3C */
    char *look;
    int ta0, ta1, ta2, ta3; /* 0x44 */
    int color, offset_color; /* 0x54 */
    int unk_05C[2];
    float x, y, z, w; /* 0x64 */
    Vec4 step; /* 0x74 */
} Fire;
typedef struct {
    int word[30];
} SmokeLook;
typedef struct {
    int unk_000[2];
    float small; /* 0x08 */
    int unk_00C[5];
    float base_width, base_height;
    float width, height; /* 0x28 */
    float depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    short frame;
    void *draw; /* 0x3C */
    char *look;
    int ta0, ta1, ta2, ta3; /* 0x44 */
    unsigned char blue, green, red, alpha; /* 0x54 */
    int offset_color, unk_05C[2];
    GunnerTask *task; /* 0x64 */
    Fire *flame;
    float phase; /* 0x6C */
    int unk_070, life;
} Smoke;
typedef struct { /* work of the task a fire hangs on */
    int unk_00[2];
    float matrix[16]; /* 0x08 */
    int unk_48[4];
    float height; /* 0x58 */
    int unk_5C[9];
    float glow; /* 0x80 */
    float x, y, z;
} BoatWork;
typedef struct {
    float x, y, z;
    short ta_list;
    char rotation_mode, fade_ease, point_count, own_uvs, own_points, shadow_alpha;
    int *ta; /* 0x14 */
    int color;
    int unk_1C[5];
    void *shape; /* 0x30 */
    int unk_34[17];
    int ta0, ta1, ta2, ta3; /* 0x78 */
    int unk_88[4];
    Vec4 way, step; /* 0x98 */
} Torch;
typedef struct {
    int unk_000[8];
    float width, height, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    short frame;
    int *ta; /* 0x3C */
    char *look;
    int ta0, ta1, ta2, ta3; /* 0x44 */
    unsigned char blue, green, red, alpha; /* 0x54 */
    int offset_color, unk_05C[2];
    float x, y, z; /* 0x64 */
    float time, rate, grow; /* 0x70 */
} Spark;
typedef struct {
    int unk_00[3];
    int width, height;
    int unk_14[2];
    unsigned address;
} FormatTexture;
typedef struct ImagePair_s {
    GunnerImage *image;
    GunnerImage *second;
} ImagePair;
typedef struct BoatOwners_s {
    GunnerTask *task[1];
} BoatOwners;


extern FormatTexture g_effect_smoke_texture;
#undef RANDOM
#define RANDOM(low, range) ((low) + (rand() & 0x7FFF) * ((range) / 32767.0f))
#define CHANCE(low, range) ((low) + rand_lfsr_unit() * (range))

#define GUNNER_FIRE_SHELL_POWER 4.0f
#define GUNNER_FIRE_SHELL_WIDTH 758.90992f
#define GUNNER_FIRE_SHELL_HEIGHT 758.90992f
#define GUNNER_FIRE_SHELL_COLOR 0xffe8e8e8
#define GUNNER_FIRE_SHELL_STEP_X_KEEP (-0.016666666f)
#define GUNNER_FIRE_SHELL_STEP_Z_KEEP (-0.016666666f)

/* Fires a shell from `from`, leaning a random way. */
void gunner_fire_shell(GunnerTask *from, GunnerWork *hearth)
{
    float sin_pitch, cos_pitch, cos_yaw, sin_yaw;
    Vec4 v;
    GunnerTask *task = (GunnerTask *)task_create(SC_TASK_KIND_SPRITE_FACING, 1, cannon_shell_update,
                                                 k_task_name_cannon_shell);
    Fire *fire;
    float reach, pitch, yaw;

    if (!task)
        return;
    fire = (Fire *)(task + 1);
    task->pos.x = from->pos.x;
    task->pos.y = from->pos.y;
    task->pos.z = from->pos.z;
    task->w = 1.0f;
    hearth->power = GUNNER_FIRE_SHELL_POWER;
    fire->width = GUNNER_FIRE_SHELL_WIDTH;
    fire->height = GUNNER_FIRE_SHELL_HEIGHT;
    fire->stretch_x = 1.0f;
    fire->stretch_y = 1.0f;
    fire->depth_scale = g_stage_effect_depth;
    fire->kind = 2;
    fire->frame = 0;
    fire->draw = (void *)&((Fire *)0)->ta0;
    fire->look = g_effect_full_uvs;
    fire->ta0 = SC_PVR_TA_SPRITE_STRIPS_2;
    fire->ta1 = SC_PVR_ISP_SPRITE;
    fire->ta2 = hearth->image->format;
    fire->ta3 = (int)hearth->image2;
    fire->color = GUNNER_FIRE_SHELL_COLOR;
    reach = hearth->spread.reach +
            math_sin_turns((rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT) * hearth->spread.reach_more;
    pitch = hearth->spread.pitch +
            math_sin_turns((rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT) * hearth->spread.pitch_more;
    yaw = hearth->spread.yaw +
          math_sin_turns((rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT) * hearth->spread.yaw_more;
    fsca((int)(yaw * SC_ANGLE_UNITS_MAX), &sin_yaw, &cos_yaw);
    fsca((int)(pitch * SC_ANGLE_UNITS_MAX), &sin_pitch, &cos_pitch);
    v.x = sin_pitch * cos_yaw * reach;
    v.z = cos_pitch * cos_yaw * reach;
    v.y = sin_yaw * reach;
    v.w = 0.0f;
    ftrv((float *)&v, (float *)&fire->x);
    fire->step.x = fire->x;
    fire->step.y = 0.0f;
    fire->step.z = fire->z;
    fire->step.w = 0.0f;
    math_vec3_normalize(&fire->step);
    fire->step.x *= GUNNER_FIRE_SHELL_STEP_X_KEEP;
    fire->step.z *= GUNNER_FIRE_SHELL_STEP_Z_KEEP;
}

#define WIDTH_RANGE 0.00765f
#define WIDTH_OFFSET (-0.0019f)
#define SMALL_LIMIT 0.009f
#define WIDTH_LIMIT 0.002f
#define POS_X_STEP_OFFSET (-0.02f)
#define POS_Z_STEP_RANGE 0.05f
#define POS_Y_STEP_RANGE 0.045f
#define POS_Y_STEP_OFFSET (-0.008f)
#define PHASE_STEP_RANGE 0.123f
#define PHASE_STEP_LEAST 0.3f
#define FRAME_END 4
#define PHASE_WRAP 4.0f
#define ARROW_FLAME_WISP_ALPHA_SWAY 96.0f
#define ARROW_FLAME_WISP_ALPHA_LEAST 63.0f

/* A wisp of smoke: it shrinks as it drifts and goes. */
void arrow_flame_wisp_update(void)
{
    GunnerTask *task = ((GunnerTask *)g_task_current);
    Smoke *work = g_task_current_work;
    float phase;
    int frame;

    work->width = work->height = work->width - rand_lfsr_unit() * WIDTH_RANGE + WIDTH_OFFSET;
    if (work->small < SMALL_LIMIT || work->width < WIDTH_LIMIT) {
        task_destroy((Task *)(task), 0);
        return;
    }
    switch (task->seed & 3) {
    case 0:
        task->pos.x += POS_X_STEP_OFFSET + rand_lfsr_unit() * WISP_DRIFT;
        break;
    case 1:
        task->pos.x -= POS_X_STEP_OFFSET + rand_lfsr_unit() * WISP_DRIFT;
        break;
    case 2:
        task->pos.x += rand_lfsr_unit() * WISP_DRIFT_SMALL;
        break;
    case 3:
        task->pos.x -= rand_lfsr_unit() * WISP_DRIFT_SMALL;
        break;
    }
    if (task->seed & 32)
        task->pos.z += rand_lfsr_unit() * POS_Z_STEP_RANGE;
    else
        task->pos.z -= rand_lfsr_unit() * POS_Z_STEP_RANGE;
    task->pos.y += rand_lfsr_unit() * POS_Y_STEP_RANGE + POS_Y_STEP_OFFSET;
    phase = work->phase;
    phase += rand_lfsr_unit() * PHASE_STEP_RANGE + PHASE_STEP_LEAST;
    frame = phase;
    if (frame >= FRAME_END) {
        frame = 0;
        phase -= PHASE_WRAP;
        work->turn = rand() & SC_ROLL_4;
    }
    work->alpha =
        (math_sin_turns(phase) + 1.0f) * ARROW_FLAME_WISP_ALPHA_SWAY + ARROW_FLAME_WISP_ALPHA_LEAST;
    work->phase = phase;
    work->frame = frame;
}

#define ARROW_FLAME_ALPHA_SWAY 96.0f
#define ARROW_FLAME_ALPHA_LEAST 63.0f
#define POS_X_RANGE 0.000009155553f
#define POS_X_OFFSET (-0.15f)
#define POS_Y_RANGE 0.2f
#define POS_Z_RANGE 0.000009155553f
#define POS_Z_OFFSET (-0.2f)
#define ARROW_FLAME_WIDTH 0.35f
#define ARROW_FLAME_HEIGHT 0.35f

/* The flame on an arrow; now and then a wisp of smoke comes off it. */
void arrow_flame_update(void)
{
    GunnerTask *task = ((GunnerTask *)g_task_current);
    Smoke *work = g_task_current_work;
    int frame;
    float phase;
    Smoke *smoke;
    GunnerTask *wisp;

    if (work->task->id != WISP_TASK_ID) {
        task_destroy((Task *)(task), 0);
        return;
    }
    if (work->flame->stretch_x > 0.0f)
        task->id = 2;
    else
        task->id = 0;
    phase = work->phase;
    phase += rand_lfsr_unit() * PHASE_STEP_RANGE + PHASE_STEP_LEAST;
    frame = (int)phase;
    if (frame >= FRAME_END) {
        frame = 0;
        phase -= PHASE_WRAP;
    }
    work->alpha = (math_sin_turns(phase) + 1.0f) * ARROW_FLAME_ALPHA_SWAY + ARROW_FLAME_ALPHA_LEAST;
    work->phase = phase;
    work->frame = frame;
    if (task->children < work->life && task->id == 2 && (rand() & SC_ROLL_16) < WISP_CHANCE &&
        g_task_capacity - g_task_active_count > ARROW_FRAMES_FREE) {
        g_task_current = (Task *)(task->parent->parent);
        wisp = (GunnerTask *)task_create(SC_TASK_KIND_SPRITE_FACING, 0, arrow_flame_wisp_update,
                                         k_task_name_arrow_flame_wisp);
        if (wisp) {
            smoke = (Smoke *)(wisp + 1);
            wisp->pos.x = work->task->pos.x + (rand() & SC_RAND_MAX) * POS_X_RANGE + POS_X_OFFSET;
            wisp->pos.y = work->task->pos.y + rand_lfsr_unit() * POS_Y_RANGE;
            wisp->pos.z = work->task->pos.z - (rand() & SC_RAND_MAX) * POS_Z_RANGE + POS_Z_OFFSET;
            wisp->w = 1.0f;
            *(SmokeLook *)smoke = *(SmokeLook *)work;
            smoke->width = ARROW_FLAME_WIDTH;
            smoke->height = ARROW_FLAME_HEIGHT;
            smoke->reload_view = 1;
            wisp->seed = rand();
        }
        g_task_current = (Task *)(task);
    }
}

typedef struct {
    GunnerTask task;
    BoatWork work;
} BoatSlot;

#define PHASE_RANGE (4.0f / 32767.0f)
#define ARCHER_FIRE_ARROW_POWER 3.0f
#define ARCHER_FIRE_ARROW_COLOR 0xffe8e8e8
#define ARCHER_FIRE_ARROW_STEP_X_KEEP (-0.0021666666f)
#define ARCHER_FIRE_ARROW_STEP_Z_KEEP (-0.0021666666f)
#define POS_Y (-0.1f)
#define BASE_WIDTH 245.99997f
#define BASE_HEIGHT 245.99997f
#define ARCHER_FIRE_ARROW_DEPTH_SCALE 1.1f

/* Shoots an arrow that leans a random way, and the flame on it. */
void archer_fire_arrow(GunnerTask *from, GunnerWork *hearth)
{
    float sin_pitch, cos_pitch, cos_yaw, sin_yaw;
    Vec4 v;
    GunnerTask *task =
        (GunnerTask *)task_create(SC_TASK_KIND_FACE, 1, arrow_update, k_task_name_arrow);
    Torch *fire;
    BoatWork *owner;
    GunnerTask *top;
    Smoke *smoke;
    GunnerTask *glow, *old;
    float reach, pitch, yaw;

    if (!task)
        return;
    fire = (Torch *)(task + 1);
    task->pos.x = from->pos.x;
    task->pos.y = from->pos.y;
    task->pos.z = from->pos.z;
    task->w = 1.0f;

    hearth->power = ARCHER_FIRE_ARROW_POWER;
    owner = &((BoatSlot *)hearth->owner)->work;
    fire->ta_list = 2;

    fire->rotation_mode = 2;

    fire->point_count = POINT_COUNT;
    fire->own_uvs = 0;
    fire->own_points = 1;
    fire->color = ARCHER_FIRE_ARROW_COLOR;
    fire->ta = &fire->ta0;
    fire->shape = g_arrow_points;
    fire->ta0 = SC_PVR_TA_POLYGON;
    fire->ta1 = SC_PVR_ISP_SPRITE;
    fire->ta2 = hearth->image->format;
    fire->ta3 = (int)hearth->image2;
    reach = hearth->spread.reach +
            math_sin_turns((rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT) * hearth->spread.reach_more;
    pitch = hearth->spread.pitch +
            math_sin_turns((rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT) * hearth->spread.pitch_more;
    yaw = hearth->spread.yaw +
          math_sin_turns((rand() & SC_RAND_MAX) * SC_RAND_TO_UNIT) * hearth->spread.yaw_more;
    fire->x = yaw;
    fire->y = pitch - owner->height;
    fire->z = 0.0f;
    fsca((int)(yaw * SC_ANGLE_UNITS_MAX), &sin_yaw, &cos_yaw);
    fsca((int)(pitch * SC_ANGLE_UNITS_MAX), &sin_pitch, &cos_pitch);
    v.x = sin_pitch * cos_yaw * reach;
    v.z = cos_pitch * cos_yaw * reach;
    v.y = sin_yaw * reach;
    v.w = 0.0f;
    ftrv((float *)&v, (float *)&fire->way);
    fire->step.x = fire->way.x;
    fire->step.y = 0.0f;
    fire->step.z = fire->way.z;
    fire->step.w = 0.0f;
    math_vec3_normalize(&fire->step);
    fire->step.x *= ARCHER_FIRE_ARROW_STEP_X_KEEP;
    fire->step.z *= ARCHER_FIRE_ARROW_STEP_Z_KEEP;
    old = ((GunnerTask *)g_task_current);
    g_task_current = (Task *)(task);
    glow = (GunnerTask *)task_create(SC_TASK_KIND_SPRITE_FACING, 1, arrow_flame_update,
                                     k_task_name_arrow_flame);
    if (glow) {
        smoke = (Smoke *)(glow + 1);
        glow->pos.x = 0.0f;
        glow->pos.y = POS_Y;
        glow->pos.z = -1.0f;
        glow->w = 1.0f;
        smoke->base_width = BASE_WIDTH;
        smoke->base_height = BASE_HEIGHT;
        smoke->width = 1.0f;
        smoke->height = 1.0f;
        smoke->depth_scale = ARCHER_FIRE_ARROW_DEPTH_SCALE;
        smoke->kind = 2;
        smoke->turn = rand() & SC_ROLL_4;
        smoke->fade_ease = 1;
        smoke->draw = (void *)&((Smoke *)0)->ta0;
        smoke->look = hearth->look2;
        smoke->ta0 = SC_PVR_TA_SPRITE_STRIPS_2;
        smoke->ta1 = SC_PVR_ISP_SPRITE;
        smoke->ta2 = hearth->image5->format;
        smoke->ta3 = (int)hearth->image6;
        *(int *)&smoke->blue = -1;
        smoke->offset_color = 0;
        smoke->phase = (rand() & SC_RAND_MAX) * (PHASE_RANGE);
        smoke->life = hearth->life;
        smoke->task = task;
        smoke->flame = (Fire *)fire;
    }
    g_task_current = (Task *)(old);
}

#define WORK_X_KEEP_RANGE (0.08f / 32767.0f)
#define LEFT_KEEP 0.0625f
#define RED_SCALE 85.0f
#define GREEN_SCALE 102.0f
#define BLUE_SCALE 136.0f
#define GROW_KEEP_LEAST 0.75f
#define GROW_KEEP_RANGE 0.2f
#define WORK_Z_KEEP_RANGE 0.08f
#define WORK_Y_KEEP 0.97f
#define WORK_Y_STEP_RANGE 0.0321f

/* A puff of gun smoke: it grows, slows down and fades. */
void gun_smoke_update(void)
{
    GunnerTask *task = ((GunnerTask *)g_task_current);
    Spark *work = g_task_current_work;
    float left;
    int count;

    left = work->time;
    left -= work->rate;
    count = left;
    if (left < 0) {
        task_destroy((Task *)(task), 0);
        return;
    }
    work->frame = count;
    work->time = left;
    left *= LEFT_KEEP;
    work->red = left * RED_SCALE;
    work->green = left * GREEN_SCALE;
    work->blue = left * BLUE_SCALE;
    work->stretch_x += work->grow;
    work->stretch_y += work->grow;
    work->grow *= GROW_KEEP_LEAST + rand_lfsr_unit() * GROW_KEEP_RANGE;
    task->pos.x += work->x;
    task->pos.y += work->y;
    task->pos.z += work->z;
    work->x *= 1.0f - (rand() & SC_RAND_MAX) * (WORK_X_KEEP_RANGE);
    work->z *= 1.0f - rand_lcg_unit() * WORK_Z_KEEP_RANGE;
    work->y *= WORK_Y_KEEP;
    work->y += rand_lfsr_unit() * WORK_Y_STEP_RANGE;
}

#define PVR_TEXTURE_WORD 0x2b200000
#define GUN_SMOKE_BURST_WIDTH 1229.9999f
#define STRETCH_X 0.1f
#define STRETCH_Y 0.1f
#define GUN_SMOKE_BURST_DEPTH_SCALE 1.5f
#define TIME 15.99f
#define GROW_LEAST 0.05f
#define GROW_RANGE 0.2f
#define SPARK_X_SCALE 0.7f
#define SPARK_Y_LEAST (-0.7f)
#define SPARK_Z_SCALE 0.7f
#define GUN_SMOKE_BURST_PVR_ISP_WORD 0x8a400000
#define COLOR 0xff334455

/* Throws up to eight puffs of gun smoke from `from`. */
void gun_smoke_burst_create(GunnerTask *from, GunnerWork *hearth)
{
    GunnerTask *task;
    Spark *spark;
    int i, ta2, ta3;
    FormatTexture *texture = &g_effect_smoke_texture;

    ta2 = texture_get_size_code(texture->width) << 3 | texture_get_size_code(texture->height) |
          PVR_TSP_WORD;
    ta3 = texture->address >> 3 & SC_PVR_TEXTURE_ADDRESS | PVR_TEXTURE_WORD;
    for (i = 0; i < PUFFS; i++) {
        task = (GunnerTask *)task_create(SC_TASK_KIND_SPRITE_FACING, 1, gun_smoke_update,
                                         k_task_name_gun_smoke);
        if (task) {
            spark = (Spark *)(task + 1);
            task->pos.x = from->pos.x + (rand_lfsr_unit() - 0.5f) * 1.0f;
            task->pos.y = from->pos.y + (rand_lfsr_unit() - 0.0f) * 1.0f;
            task->pos.z = from->pos.z + RANDOM(-0.5f, 1.0f) * 1.0f;
            task->w = 1.0f;
            spark->width = spark->height = GUN_SMOKE_BURST_WIDTH;
            spark->stretch_x = STRETCH_X;
            spark->stretch_y = STRETCH_Y;
            spark->depth_scale = GUN_SMOKE_BURST_DEPTH_SCALE;
            spark->kind = 2;
            spark->turn = rand() & SC_ROLL_4;
            spark->wide_uvs = 1;
            spark->ta = &spark->ta0;
            spark->look = g_smoke_images_a;
            spark->time = TIME;
            spark->rate = CHANCE(0.25f, 0.15f);
            spark->grow = RANDOM(GROW_LEAST, GROW_RANGE);
            spark->x = (rand_lcg_unit() - 0.5f) * SPARK_X_SCALE;
            spark->y = RANDOM(SPARK_Y_LEAST, 1.0f) * 0.3f;
            spark->z = (rand_lfsr_unit() - 0.5f) * SPARK_Z_SCALE;
            spark->ta0 = SC_PVR_TA_SPRITE;
            spark->ta1 = GUN_SMOKE_BURST_PVR_ISP_WORD;
            spark->ta2 = ta2;
            spark->ta3 = ta3;
            *(int *)&spark->blue = COLOR;
            spark->offset_color = 0;
        } else {
            i = 8;
        }
    }
}

#define POWER_STEP_LEAST 0.8f
#define POWER_STEP_RANGE 0.3f
#define SWING_SWAY 0.12f
#define TIME_STEP_LEAST 0.8f
#define TIME_STEP_RANGE 0.4f
#define HEAT_STEP_RANGE 50.0f
#define GUNNER_HEAT_LIMIT 123.0f
#define POWER_SCALE 1.5f

/* A gunner: fires a shell from time to time, and the light of the shot dies down. */
void gunner_update(void)
{
    Vec4 v;
    GunnerTask *task = ((GunnerTask *)g_task_current);
    GunnerWork *work = g_task_current_work;
    GunnerTask *top = work->owner;
    BoatWork *owner = (BoatWork *)(top + 1);
    float power, swing, time;

    ld_ext((float(*)[4])owner->matrix);
    if (!g_task_paused) {
        if (work->power > 0.0f) {
            power = work->power;
            power -= CHANCE(POWER_STEP_LEAST, POWER_STEP_RANGE) * 0.036363636f;
            if (power < 0.0f)
                power = 0.0f;
            work->power = power;
            owner->glow = power;
            v.x = math_sin_turns(power * 2.5f) * power * 0.043f;
            swing = math_sin_turns(power) * power * SWING_SWAY;
            v.y = (swing + -0.7f) * power * 0.063f;
            v.z = (swing + 0.85f) * power * 0.15f;
            v.w = 0.0f;
            ftrv((float *)&v, (float *)&v);
            owner->x = v.x;
            owner->y = v.y;
            owner->z = v.z;
        }
        ftrv((float *)work->place, (float *)&task->pos);
        task->w = 1.0f;
        time = work->time;
        time -= RANDOM(TIME_STEP_LEAST, TIME_STEP_RANGE);
        if (time < 0.0f) {
            work->heat += CHANCE(0.0f, HEAT_STEP_RANGE);
            if (work->heat > GUNNER_HEAT_LIMIT) {
                power = work->heat * POWER_SCALE;
                work->heat = 0.0f;
            } else {
                power = work->heat;
            }
            time = work->rest + power;
            gunner_fire_shell(task, work);
            gun_smoke_burst_create(task, work);
        }
        work->time = time;
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

#define ARCHER_HEAT_LIMIT 203.0f
#define WAIT_LEAST 1.5f
#define WAIT_RANGE 3.0f
#define WAIT_KEEP 0.25f

/* An archer: shoots a new arrow from time to time. */
void archer_update(void)
{
    GunnerTask *task = ((GunnerTask *)g_task_current);
    GunnerWork *work = g_task_current_work;
    GunnerTask *top = work->owner;
    BoatWork *owner = (BoatWork *)(top + 1);
    float time, wait;

    ld_ext((float(*)[4])owner->matrix);
    if (!g_task_paused) {
        ftrv((float *)work->place, (float *)&task->pos);
        task->w = 1.0f;
        time = work->time;
        time -= RANDOM(TIME_STEP_LEAST, TIME_STEP_RANGE);
        if (time < 0.0f) {
            work->heat += CHANCE(0.0f, HEAT_STEP_RANGE);
            if (work->heat > ARCHER_HEAT_LIMIT) {
                wait = work->heat * RANDOM(WAIT_LEAST, WAIT_RANGE);
                work->heat = 0.0f;
            } else {
                wait = work->heat;
                if (!(rand() & SC_ROLL_8))
                    wait *= WAIT_KEEP;
            }
            time = work->rest + wait * EXTRA_REST_SHARE;
            archer_fire_arrow(task, work);
        }
        work->time = time;
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

#define TIME_RANGE (1.0f / 32767.0f)

/* Starts a gunner at `place`, on task `index` of `owners`. */
void gunner_create(Vec4 *place, void *images, void *owners, int index, float rest, void *spread,
                   char *look)
{
    GunnerTask *owner = ((BoatOwners *)owners)->task[index];
    GunnerTask *task =
        (GunnerTask *)task_create(SC_TASK_KIND_SELF_DRAWN, 1, gunner_update, k_task_name_gunner);
    GunnerWork *work = (GunnerWork *)(task + 1);

    work->place = place;
    work->spread = *(FireSpread *)spread;
    work->owner = owner;
    work->rest = rest;
    work->time = (rand() & SC_RAND_MAX) * rest * (TIME_RANGE);
    *(Image *)&work->image = ((Image *)images)[1];
    work->image->format |= SC_PVR_TSP_BLEND;
    *(Image *)&work->image3 = ((Image *)images)[4];
    work->image3->format |= SC_PVR_TSP_ADD;
    work->look = look;
    if (0)
        work->owner = owner; /* SHC regalloc barrier */
}

/* === 8c086000 === */


typedef struct {
    void *owner;
    int unk_004[4];
    Shape shape; /* 0x14 */
    int boat;
    float rest, time;
    int unk_038[2];
    int look, look2;
    Image surface[3]; /* 0x48 */
    int life;
} ArcherWork;


extern char k_task_name_archer[];

/* Starts an archer, with three pictures. */
void archer_create(void *owner, register void *surfaces, void *table, register int index,
                   float scale, void *shape, int look, int look2)
{
    register Task *task;
    register ArcherWork *work;

    index = (int)((Owners *)table)->entry[index];
    task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, archer_update, k_task_name_archer);
    work = (ArcherWork *)(task + 1);

    work->owner = owner;
    work->shape = *(Shape *)shape;
    work->boat = index;
    work->rest = scale;
    work->time = (rand() & SC_RAND_MAX) * scale * 3.051851e-5f;
    work->surface[0] = ((Image *)surfaces)[2];
    work->surface[0].texture->format |= 0x94B1A0C0;
    work->surface[1] = ((Image *)surfaces)[4];
    work->surface[1].texture->format |= SC_PVR_TSP_ADD;
    work->surface[2] = ((Image *)surfaces)[3];
    work->surface[2].texture->format |= SC_PVR_TSP_ADD;
    work->look = look;
    work->look2 = look2;
    work->life = (1.0f - stage_get_effect_load() * 0.3f) * 15.0f;
}