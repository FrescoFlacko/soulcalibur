/* @unit 8c0733a0-8c074d20 @fill NOP:00 -round=zero -speed */
/* Sets up the fire cavern: sparks, shining water and flames. */
#include "game/sh4_math.h"
#include "game/sc_gameplay_defs.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;
    int unk_30, unk_34, index, unk_3C;
} Task;

/* --- 0x8c0733a0..0x8c073560 --- */
typedef struct {
    short v[44];
} Half;
typedef struct {
    short head[11];
    Half half[2];
} Pose;
typedef struct {
    char unk_000[0x1c0];
    Pose *pose;
    Half half[2];
    char unk_274[0x2cc - 0x274];
    float wind_x, wind_y, wind_z;
} MatchState;
typedef struct {
    int step, count;
    char unk_08[12];
    Half *from0, *to0, *from1, *to1;
} Pair;
typedef struct {
    char unk_00[28];
    unsigned address;
    char unk_20[16];
    unsigned param;
    char unk_34[12];
} Texture;
typedef struct {
    int unk_00, unk_04, tsp;
    unsigned texture;
    float u, v;
    int unk_18;
    float m[12];
    float x, y, z;
} Sheet;
typedef struct {
    Texture *frames;
    Sheet *sheet;
    int count;
    float du, dv, time, step;
    int unk_1C;
    float base_y, unk_24, size, phase, rate, range;
    Vec3 rot;
    int kind, tsp;
} Film;

/* --- 0x8c073560..0x8c0738e0 --- */
typedef struct {
    int unk_00[10];
    float drift_x, drift_z;
    int unk_30[7];
    int flags;
    int unk_50;
    unsigned char blue, green, red, alpha;
    int unk_58[3];
    float dx, dy, dz;
    int unk_70;
    unsigned char blue2, green2, red2, alpha2;
    float speed;
    int unk_7C;
    float left, scale;
} Spark;

/* --- 0x8c0738e0..0x8c073ac0 --- */
typedef struct {
    unsigned v[8];
} Header;
typedef struct {
    unsigned parameter;
    unsigned isp;
    unsigned tsp;
    unsigned texture;
    unsigned color;
    unsigned offset;
} ColorPacket;

typedef struct {
    Header head;
    Vec4 at;
    int unk_30;
    int most;
} Fire;
typedef struct {
    ColorPacket head;
    int pad[2];
    Vec4 at;
    int unk_30;
    int most;
} FireInit;
typedef struct {
    char unk_00[32];
    float u, v, sx, sy, sz;
    unsigned char ta_list, reload_view, on_ground, flip, wide_uvs, fade_ease;
    short frame;
    Header *packet;
    void *texture;
    Header own;
    Vec3 way;
    int unk_70;
    unsigned color0;
    float speed;
    int unk_7C;
    float life, fade;
} SparkInit;

/* --- 0x8c073ac0..0x8c073d60 --- */
typedef struct {
    Texture *texture;
    unsigned mode;
} Skin;
typedef struct {
    unsigned parameter, isp, tsp, texture;
} Packet;
typedef struct {
    int v[4];
} Corner;
typedef struct {
    float nx, ny, nz;
    short ta_list;
    unsigned char rotation_mode, fade_ease, point_count, own_uvs, own_points, shadow_alpha;
    Packet *packet;
    union {
        unsigned all;
        unsigned char part[4];
    } color;
    int offset_color;
    char unk_20[16];
    Corner corner[4];
    char unk_70[8];
    Packet own;
    char unk_88[16];
    Skin *skins;
    float time, glow;
} Shine;
typedef struct {
    char unk_00[56];
    Vec3 eye;
    char unk_44[16];
    Vec3 look;
} Camera;
typedef struct {
    char unk_00[0x17afe0];
    char table[32];
} StageMem;

/* --- 0x8c073d60..0x8c074d20 --- */
typedef struct {
    char unk_00[0x44];
    int end_mem; /* 0x44 */
    Skin skin0; /* 0x48 */
    Skin skin1; /* 0x50 */
    Skin skin2; /* 0x58 */
    void *tex0; /* 0x60 */
    void *tex1; /* 0x64 */
} BossWork;

typedef struct {
    char unk_00[32];
    float u, v, sx, sy, sz; /* 0x20..0x30 */
    unsigned char ta_list; /* 0x34 */
    unsigned char reload_view; /* 0x35 */
    unsigned char on_ground; /* 0x36 */
    unsigned char odd; /* 0x37 */
    unsigned char wide_uvs; /* 0x38 */
    unsigned char fade_ease; /* 0x39 */
    unsigned short frame; /* 0x3A */
    ColorPacket *packet; /* 0x3C */
    void *frames; /* 0x40 */
    ColorPacket own; /* 0x44..0x58 */
    char unk_5C[8]; /* 0x5C..0x63 */
    Vec4 at; /* 0x64..0x73 */
    unsigned color0; /* 0x74 */
    float time, rate; /* 0x78, 0x7C */
    char unk_80[12]; /* 0x80..0x8B */
    float flicker, depth; /* 0x8C, 0x90 */
} LampWork;

extern MatchState g_match;
extern StageMem *g_work_ram;
extern Task *g_task_current;
extern void *g_task_current_work;
extern int g_task_paused;
extern int g_task_prewarming;
extern int g_palette_dirty_banks;
extern Corner g_water_shine_corners[4];
extern int g_stage_fire_cavern_objects[];
extern float g_stage_effect_depth;
extern Vec4 *g_stage_position_list;
typedef struct {
    short n;
} CountBox;
extern CountBox g_stage_position_count;
extern char k_task_name_fire_cavern_light_blur[], k_task_name_fire_spark[],
    k_task_name_water_shine[];
extern char k_task_name_fire_cavern_boss[], k_task_name_stage_lamp_flame[],
    k_task_name_stage_flame_flicker[], k_task_name_fire_cavern_flame2[];
extern char k_task_name_fire_cavern_flame3[], k_task_name_fire_cavern_flame4[],
    k_task_name_fire_spark_emitter[], k_task_name_stage_lamp_glow[],
    k_task_name_fire_cavern_palette_blink[];
extern char g_effect_full_uvs[], g_vec4_origin[], g_view_matrix[];

extern void stage_fire_cavern_light_blur_update(void);
extern void stage_fire_cavern_boss_update(void);
extern void stage_lamp_flame_on_joint_update(void);
extern void stage_flame33_flicker_update(void);
extern void stage_flame16_flicker_update(void);
extern void stage_lamp_glow_on_joint_update(void);
extern Task *task_create(int, int, void (*)(void), char *);
extern void task_destroy(Task *, int);
extern int task_pool_init(int, int);
extern void texture_free_stage_pages(void);
extern void wind_init_rotating_strong(void);
extern void task_run_all(void);
extern int archive_get_entry(int, int);
extern void texture_load_pal4(int, int, int, Skin *, char *);
extern int texture_create_uv_grid(void **, int, int, int, int, int, int, int, int, int, int, int,
                                  int);
extern int ring_is_outside(float, float);
extern int stage_objects_create(int, void *);
extern void water_create(int, int, int, float, float, float, float, float, float, int,
                         void (*)(void));
extern void palette_shift_from_color(int y, int height, float shade, int mode);
extern void math_load_matrix_and_translate(char *, char *);
extern void math_vec3_normalize(Vec3 *);
extern void math_mtx_rot_zyx(float *, float, float, float);
extern float rand_lfsr_unit(void), math_sin_turns(float), math_cos_turns(float), math_floor(float);
extern float math_get_last_cos(void), stage_get_effect_load(void);
extern int math_fract(float);
extern int rand(void);

#define RANDOM(range) ((float)(rand() & 0x7fff) * ((range) / 32767.0f))

/* Starts the task that follows both fighters. */
int stage_fire_cavern_light_blur_create(int arg)
{
    Task *task = task_create(SC_TASK_KIND_NO_DRAW, 1, stage_fire_cavern_light_blur_update,
                             k_task_name_fire_cavern_light_blur);
    Pair *p = (Pair *)(task + 1);
    Pose *pose = g_match.pose;
    p->step = 0;
    p->count = 1;
    p->from0 = &pose->half[1];
    p->to0 = &g_match.half[1];
    p->from1 = &pose->half[0];
    p->to1 = &g_match.half[0];
    return arg;
}

/* Plays the frames of a texture on a sheet that scrolls and pulses. */
void water_scrolling_sheet_update(void)
{
    Film *f = (Film *)g_task_current_work;
    Sheet *s;
    Texture *frame;
    float time, step, c, a, k;
    int n;
    time = f->time;
    step = f->step;
    time += step;
    n = (int)time;
    if (step > 0.0f) {
        if (n >= f->count) {
            n = 0;
            time -= (float)f->count;
        }
    } else if (time < 0.0f) {
        int count = f->count;
        time += (float)count;
        n = count - 1;
    }
    f->time = time;
    s = f->sheet;
    c = s->u;
    c += f->du;
    if (c > 2.0f)
        c -= 1.0f;
    else if (c < 0.0f)
        c += 2.0f;
    s->u = c;
    c = s->v;
    c += f->dv;
    if (c > 2.0f)
        c -= 1.0f;
    else if (c < 0.0f)
        c += 2.0f;
    s->v = c;
    frame = &f->frames[n];
    s->texture = (frame->address >> 3 & SC_PVR_TEXTURE_ADDRESS) | 0xab000000;
    a = f->phase;
    a += rand_lfsr_unit() * f->rate;
    f->phase = a;
    k = f->range;
    s->y = f->size = f->base_y - k + math_sin_turns(a) * k - 0.05f;
    s->x = 0.0f;
    s->z = 0.0f;
    math_mtx_rot_zyx(s->m, f->rot.x, f->rot.y, f->rot.z);
    s->tsp = f->tsp;
}

#define SHOWER_FRAMES 16
#define SHOWER_FRAMES_F 16.0f
#define SPARK_FADE_START 0.4f
#define SPARK_FADE_SCALE 2.5f
#define SPARK_FALL_KEEP 0.93f
#define WIND_LIFT 0.01f
#define SPARK_SLOW_FALL 0.04f
#define SHINE_ALPHA_SWAY 55.0f
#define SHINE_ALPHA_MIDDLE 200.0f
#define FLAME_RATE_RANGE 0.1f
#define FLAME_RATE_RANGE_SMALL 0.05f
#define FIRE_COLOR 0xffffffff
#define SPARKS_LOAD_SHARE 0.2f
#define SPARKS_MOST 17.0f
#define PALETTE_BANK_BIT 0x1000
#define SHADE_KEEP (-0.57f)
#define SHADE_STEP 0.23f
#define FIRE_CAVERN_PALETTE_BLINK_PALETTE_START 392
#define FIRE_CAVERN_PALETTE_BLINK_PALETTE_COLORS 8
#define FIRE_CAVERN_PALETTE_BLINK_PALETTE_SHIFT_COLOR 7

/* Darkens the strip at the bottom in a slow wave. */
void stage_fire_cavern_palette_blink(void)
{
    float *phase = (float *)g_task_current_work;
    float a, shade;
    a = *phase;
    a += (rand() & SC_RAND_MAX) * 2.4414806e-6f + 0.0f;
    a -= math_floor(a);
    *phase = a;
    shade = math_sin_turns(a) + 1.0f;
    shade *= SHADE_KEEP;
    shade += SHADE_STEP;
    palette_shift_from_color(FIRE_CAVERN_PALETTE_BLINK_PALETTE_START,
                             FIRE_CAVERN_PALETTE_BLINK_PALETTE_COLORS, shade,
                             FIRE_CAVERN_PALETTE_BLINK_PALETTE_SHIFT_COLOR);
    g_palette_dirty_banks |= PALETTE_BANK_BIT;
}

#define LEFT_STEP_RANGE 0.000018311105f
#define LEFT_STEP_LEAST 0.6f
#define SPEED_OFFSET 0.4f
#define FULL_ALPHA 255
#define GREEN_SCALE 80.0f
#define BLUE_SCALE 98.0f
#define DRIFT_X_STEP_RANGE 6.1037014e-7f
#define DRIFT_Z_STEP_RANGE 6.1037014e-7f
#define SPEED_KEEP 0.99f

/* A spark in the wind: it lights up, burns and fades. */
void fire_spark_update(void)
{
    Task *task = g_task_current;
    Spark *p = (Spark *)g_task_current_work;
    register MatchState *world;
    float left = p->left;
    float speed;
    float dx;
    float dz;

    left -= (rand() & SC_RAND_MAX) * LEFT_STEP_RANGE + LEFT_STEP_LEAST;
    if (0.0f > left) {
        task_destroy(task, 0);
        return;
    }
    p->left = left;
    dz = left * p->scale;
    if (dz > SPARK_FADE_START) {
        dz += -0.4f;
        dz = 1.0f - (dz * SPARK_FADE_SCALE);
        speed = 1.0f - dz * dz;
        dz = math_sin_turns(speed * 0.25f);
        p->alpha = p->alpha2 * dz;
        if (!(rand() & SC_ROLL_8)) {
            p->green++;
            p->blue += 1;
            p->green2++;
            p->blue2 += 1;
        }
    } else {
        if (dz < 0.125f) {
            dz *= 7.6999994f;
        } else {
            speed = SPEED_OFFSET - dz;
            dz = speed * 3.5f;
        }
        p->alpha = FULL_ALPHA;
        p->red = (dz * 75.0f);
        p->green = dz * GREEN_SCALE;
        p->blue = dz * BLUE_SCALE;
        p->flags = 0xc000000 | p->flags & 0x3ffffff;
        p->dy *= SPARK_FALL_KEEP;
    }
    p->drift_x += (rand() & SC_RAND_MAX) * DRIFT_X_STEP_RANGE;
    p->drift_z += (SC_RAND_MAX & rand()) * DRIFT_Z_STEP_RANGE;
    speed = p->speed;
    speed *= SPEED_KEEP;
    p->speed = speed;
    speed += speed * math_sin_turns(math_fract(left * 100.0f));
    world = &g_match;
    dx = world->wind_x * p->drift_x;
    dz = world->wind_z * p->drift_z;
    task->x += (p->dx + dx) * speed;
    task->z += (p->dz + dz) * speed;
    task->y += p->dy + WIND_LIFT * world->wind_y;
    if (p->dy < SPARK_SLOW_FALL) {
        p->dy += (rand() & SC_RAND_MAX) * 1.0071108e-7f - rand_lfsr_unit() * 0.0005f;
    }
}

#define WAY_X_RANGE 0.6f
#define WAY_X_OFFSET 0.3f
#define WAY_Z_RANGE 0.6f
#define WAY_Z_OFFSET 0.3f
#define SPEED 0.01f
#define WIDTH 0.45f

/* A fire: throws out sparks as long as it has fewer than it may. */
void fire_spark_emitter_update(void)
{
    Task *task = g_task_current, *n;
    Fire *f = (Fire *)g_task_current_work;
    SparkInit *spark_init;
    if (!g_task_paused && task->children < f->most) {
        n = task_create(SC_TASK_KIND_SPRITE_FACING, 1, fire_spark_update, k_task_name_fire_spark);
        if (n) {
            spark_init = (SparkInit *)(n + 1);
            spark_init->way.x = rand_lfsr_unit() * WAY_X_RANGE - WAY_X_OFFSET;
            spark_init->way.z = rand_lfsr_unit() * WAY_Z_RANGE - WAY_Z_OFFSET;
            n->x = f->at.x + spark_init->way.x;
            n->z = f->at.z + spark_init->way.z;
            n->w = 1.0f;
            n->y = f->at.y + rand_lfsr_unit() * 0.1f;
            math_vec3_normalize(&spark_init->way);
            spark_init->own = f->head;
            spark_init->own.v[4] = spark_init->color0 = 0xaa4c300f;
            spark_init->speed = SPEED;
            spark_init->u = spark_init->v = 491.99995f;
            spark_init->sx = spark_init->sy = WIDTH;
            spark_init->sz = 1.0f;
            spark_init->ta_list = 2;
            spark_init->flip = rand() & SC_ROLL_4;
            spark_init->fade_ease = 1;
            spark_init->packet = &spark_init->own;
            spark_init->texture = g_effect_full_uvs;
            spark_init->life =
                (float)(rand() & SC_RAND_MAX) * 0.0020447402f + rand_lfsr_unit() * 67.0f + 2.0f;
            spark_init->fade = 1.0f / spark_init->life;
        }
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

/* Keeps the shine under the camera, facing it, and plays its 16 textures backwards. */
void water_shine_update(void)
{
    Task *task = g_task_current;
    Shine *shine = (Shine *)g_task_current_work;
    Task *parent = task->parent;
    Camera *camera = *(Camera **)(parent + 1);
    float a;
    int n;
    task->x = camera->eye.x;
    task->y = -camera->eye.y + 1.0f;
    task->z = camera->eye.z;
    shine->nx = -camera->look.x;
    shine->nz = -camera->look.z;
    shine->ny = camera->look.y;
    a = shine->time;
    a += rand_lfsr_unit() * 0.1f + 0.25f;
    n = (int)a;
    if (n >= SHOWER_FRAMES) {
        a -= SHOWER_FRAMES_F;
        n = 0;
    }
    shine->time = a;
    shine->own.texture = shine->skins[15 - n].mode;
    a = shine->glow;
    a -= rand_lfsr_unit() * 0.03f;
    a -= math_floor(a);
    shine->glow = a;
    shine->color.part[3] = (int)(math_cos_turns(a) * SHINE_ALPHA_SWAY + SHINE_ALPHA_MIDDLE);
}

#define POINT_COUNT 4
#define WATER_SHINE_COLOR 0xddffffff
#define OFFSET_COLOR 0x201000
#define CORNER_COUNT 4
#define SKIN_BANK 19

/* Starts the shine on the water, with its 16 textures at `base`; returns the end of them. */
Skin *water_shine_create(int file, unsigned base)
{
    Task *task = task_create(SC_TASK_KIND_FACE, 1, water_shine_update, k_task_name_water_shine);
    Shine *shine = (Shine *)(task + 1);
    Skin *skin = (Skin *)((base + SC_ALIGN_32) & ~SC_ALIGN_32), *end;
    int i;
    end = skin + 16;
    shine->skins = skin;
    shine->nx = 0.0f;
    shine->ny = 0.0f;
    shine->nz = 0.0f;
    task->w = 1.0f;
    shine->ta_list = 2;
    shine->rotation_mode = 1;
    shine->point_count = POINT_COUNT;
    shine->own_points = 0;
    shine->packet = &shine->own;
    shine->color.all = WATER_SHINE_COLOR;
    shine->offset_color = OFFSET_COLOR;
    for (i = 0; i < CORNER_COUNT; i++)
        shine->corner[i] = g_water_shine_corners[i];
    file = archive_get_entry(file, 4);
    for (i = 0; i < 16; i++) {
        texture_load_pal4(archive_get_entry(file, i), 1, SKIN_BANK, skin, g_work_ram->table);
        skin++;
    }
    shine->own.parameter = SC_PVR_TA_POLYGON;
    shine->own.isp = SC_PVR_ISP_SPRITE;
    shine->own.tsp = shine->skins->texture->param | SC_PVR_TSP_BLEND;
    return end;
}

#define TASK_POOL_SIZE 200
#define SKIN0_BANK 16
#define SKIN2_BANK 17
#define SKIN1_BANK 18
#define TEX0_COUNT 33
#define TEX0_CELL_WIDTH 40
#define TEX0_CELL_HEIGHT 39
#define TEX0_COLUMNS 6
#define TEX0_SHEET_WIDTH 256
#define TEX0_SHEET_HEIGHT 256
#define TEX1_COUNT 16
#define TEX1_CELL_WIDTH 24
#define TEX1_CELL_HEIGHT 24
#define TEX1_COLUMNS 4
#define TEX1_SHEET_WIDTH 128
#define TEX1_SHEET_HEIGHT 128
#define WIDTH_RANGE 0.1f
#define WIDTH_LEAST 0.9f
#define HEIGHT_RANGE 0.1f
#define HEIGHT_LEAST 0.9f
#define Y_STEP (-0.1f)
#define TEX2_COUNT 16
#define TEX2_CELL_WIDTH 24
#define TEX2_CELL_HEIGHT 24
#define TEX2_COLUMNS 4
#define TEX2_SHEET_WIDTH 128
#define TEX2_SHEET_HEIGHT 128
#define SINE_KEEP 0.0013f
#define COSINE_KEEP 0.0013f
#define WATER_FIRST_TEXTURE 70
#define WATER_FRAMES 16
#define WATER_STEP 0.45f
#define WATER_RANGE 0.05f
#define WATER_RATE 0.02f
#define WATER_BLEND 0x08000000
#define FIRE_CAVERN_PALETTE_START 384
#define FIRE_CAVERN_PALETTE_COLORS 16
#define PALETTE_SHIFT_LEVEL (-0.2f)
#define FIRE_CAVERN_PALETTE_SHIFT_COLOR 13

/* Sets up the fire cavern: the textures, one flame per lamp and torch in several layers, the sparks, the reflections
 * in the water and the glowing water itself. The flames differ only in size, colour, speed and flicker. With both
 * fighters' effects at full load the extra layers are left out. */
int stage_fire_cavern_setup(int base, int file)
{
    Task *task;
    BossWork *boss;
    void *tex0, *tex1, *tex2;
    Vec4 *place, *p_save, *p_plus5;
    int idx, n, n_save;
    float x, y, z;
    float sine, cosine;
    int sub;
    float *pf;
    volatile int *vp;
    int v0;

    /* SHC regalloc barrier */
    if (0) {
        int v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15, v16, v17, v18, v19,
            v20, v21, v22, v23, v24, v25, v26, v27, v28, v29, v30, v31, v32, v33, v34, v35, v36,
            v37, v38, v39, v40, v41, v42, v43, v44, v45, v46, v47, v48, v49, v50, v51, v52, v53,
            v54, v55, v56, v57, v58, v59, v60, v61, v62, v63, v64, v65, v66, v67, v68, v69, v70,
            v71, v72, v73, v74, v75, v76, v77, v78, v79, v80, v81, v82, v83, v84, v85, v86, v87,
            v88, v89, v90, v91, v92, v93, v94, v95, v96, v97, v98, v99, v100;
        *vp = v0;
        *vp = v1;
        *vp = v2;
        *vp = v3;
        *vp = v4;
        *vp = v5;
        *vp = v6;
        *vp = v7;
        *vp = v8;
        *vp = v9;
        *vp = v10;
        *vp = v11;
        *vp = v12;
        *vp = v13;
        *vp = v14;
        *vp = v15;
        *vp = v16;
        *vp = v17;
        *vp = v18;
        *vp = v19;
        *vp = v20;
        *vp = v21;
        *vp = v22;
        *vp = v23;
        *vp = v24;
        *vp = v25;
        *vp = v26;
        *vp = v27;
        *vp = v28;
        *vp = v29;
        *vp = v30;
        *vp = v31;
        *vp = v32;
        *vp = v33;
        *vp = v34;
        *vp = v35;
        *vp = v36;
        *vp = v37;
        *vp = v38;
        *vp = v39;
        *vp = v40;
        *vp = v41;
        *vp = v42;
        *vp = v43;
        *vp = v44;
        *vp = v45;
        *vp = v46;
        *vp = v47;
        *vp = v48;
        *vp = v49;
        *vp = v50;
        *vp = v51;
        *vp = v52;
        *vp = v53;
        *vp = v54;
        *vp = v55;
        *vp = v56;
        *vp = v57;
        *vp = v58;
        *vp = v59;
        *vp = v60;
        *vp = v61;
        *vp = v62;
        *vp = v63;
        *vp = v64;
        *vp = v65;
        *vp = v66;
        *vp = v67;
        *vp = v68;
        *vp = v69;
        *vp = v70;
        *vp = v71;
        *vp = v72;
        *vp = v73;
        *vp = v74;
        *vp = v75;
        *vp = v76;
        *vp = v77;
        *vp = v78;
        *vp = v79;
        *vp = v80;
        *vp = v81;
        *vp = v82;
        *vp = v83;
        *vp = v84;
        *vp = v85;
        *vp = v86;
        *vp = v87;
        *vp = v88;
        *vp = v89;
        *vp = v90;
        *vp = v91;
        *vp = v92;
        *vp = v93;
        *vp = v94;
        *vp = v95;
        *vp = v96;
        *vp = v97;
        *vp = v98;
        *vp = v99;
        *vp = v100;
    } /* SHC regalloc barrier */
    texture_free_stage_pages();
    wind_init_rotating_strong();
    base = task_pool_init(base, TASK_POOL_SIZE);
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, stage_fire_cavern_boss_update,
                       k_task_name_fire_cavern_boss);
    boss = (BossWork *)(task + 1);
    g_task_current = task;
    texture_load_pal4(archive_get_entry(file, 1), 1, SKIN0_BANK, &boss->skin0, g_work_ram->table);
    texture_load_pal4(archive_get_entry(file, 2), 1, SKIN2_BANK, &boss->skin2, g_work_ram->table);
    texture_load_pal4(archive_get_entry(file, 3), 1, SKIN1_BANK, &boss->skin1, g_work_ram->table);
    base = stage_fire_cavern_light_blur_create(base);
    {
        Vec4 *dst = g_stage_position_list;
        int cnt = g_stage_position_count.n;
        Vec4 *src = dst;
        int i;
        for (i = 0; i < cnt; i++) {
            if (i == 11)
                src++;
            *dst++ = *src++;
        }
        g_stage_position_count.n--;
    }
    place = g_stage_position_list;
    base = texture_create_uv_grid(&tex0, base, TEX0_COUNT, TEX0_CELL_WIDTH, TEX0_CELL_HEIGHT, 0, 1,
                                  TEX0_COLUMNS, TEX0_SHEET_WIDTH, TEX0_SHEET_HEIGHT, 0, 0, 0);
    base = texture_create_uv_grid(&tex1, base, TEX1_COUNT, TEX1_CELL_WIDTH, TEX1_CELL_HEIGHT, 0, 0,
                                  TEX1_COLUMNS, TEX1_SHEET_WIDTH, TEX1_SHEET_HEIGHT, 0, 0, 0);
    boss->tex0 = tex0;
    boss->tex1 = tex1;

    /* S-Fire */
    x = place->x;
    y = place->y;
    z = place->z;
    while (!ring_is_outside(x, z)) {
        task = task_create(SC_TASK_KIND_SPRITE, 1, stage_lamp_flame_on_joint_update,
                           k_task_name_stage_lamp_flame);
        if (task) {
            LampWork *w = (LampWork *)(task + 1);
            w->at.x = x;
            w->at.y = y;
            w->at.z = z;
            w->at.w = 1.0f;
            w->u = 245.99997f;
            w->v = 0.59999995f;
            w->sx = RANDOM(WIDTH_RANGE) + WIDTH_LEAST;
            w->sy = RANDOM(HEIGHT_RANGE) + HEIGHT_LEAST;
            w->sz = g_stage_effect_depth;
            w->ta_list = 2;
            w->reload_view = 1;
            w->on_ground = 1;
            w->odd = rand() & 1;
            w->wide_uvs = 0;
            w->frame = 0;
            w->packet = &w->own;
            w->frames = tex0;
            w->fade_ease = 1;
            w->own.parameter = SC_PVR_TA_SPRITE_STRIPS_2;
            w->own.isp = SC_PVR_ISP_SPRITE;
            w->own.tsp = boss->skin0.texture->param | SC_PVR_TSP_ADD;
            w->own.texture = boss->skin0.mode;
            w->own.color = w->color0 = 0xc8e8e8ff;
            w->own.offset = 0;
            w->rate = RANDOM(FLAME_RATE_RANGE) + 0.45f;
            w->time = rand_lfsr_unit() * 66.0f;
            place++;
            x = place->x;
            y = place->y;
            z = place->z;
        }
    }

    idx = 0;
    n = 6;
    p_save = place;
    p_plus5 = place + 5;
    n_save = n;

    /* N-Fire */
    while (n-- > 1) {
        LampWork *w;
        task = task_create(SC_TASK_KIND_SPRITE, 1, stage_flame33_flicker_update,
                           k_task_name_stage_flame_flicker);
        w = (LampWork *)(task + 1);
        task->index = idx++;
        x = place->x;
        y = place->y;
        z = place->z;
        w->at.x = task->x = x;
        task->y = y;
        w->at.y = y;
        task->z = z;
        w->at.z = z;
        w->at.w = task->w = 1.0f;
        w->u = 491.99995f;
        w->v = 0.84999995f;
        w->sx = RANDOM(WIDTH_RANGE) + WIDTH_LEAST;
        w->sy = RANDOM(HEIGHT_RANGE) + HEIGHT_LEAST;
        w->sz = g_stage_effect_depth * 1.1f;
        w->ta_list = 2;
        w->reload_view = 1;
        w->on_ground = 1;
        w->odd = rand() & 1;
        w->wide_uvs = 0;
        w->frame = 0;
        w->packet = &w->own;
        w->frames = tex0;
        w->fade_ease = 1;
        w->own.parameter = SC_PVR_TA_SPRITE_STRIPS_2;
        w->own.isp = SC_PVR_ISP_SPRITE;
        w->own.tsp = boss->skin0.texture->param | SC_PVR_TSP_ADD;
        w->own.texture = boss->skin0.mode;
        w->own.color = w->color0 = 0xc0ffe8e8;
        w->own.offset = 0;
        w->rate = RANDOM(FLAME_RATE_RANGE) + 0.45f;
        w->time = rand_lfsr_unit() * 66.0f;
        w->depth = 0.05f;
        w->flicker = rand_lfsr_unit();
        place++;
    }

    /* N-Fire2 */
    place = p_save;
    n = n_save;
    while (n-- > 1) {
        LampWork *w;
        task = task_create(SC_TASK_KIND_SPRITE, 1, stage_flame16_flicker_update,
                           k_task_name_fire_cavern_flame2);
        w = (LampWork *)(task + 1);
        task->index = idx++;
        x = place->x;
        y = place->y;
        z = place->z;
        w->at.x = task->x = x;
        y += Y_STEP;
        w->at.y = task->y = y;
        w->at.z = task->z = z;
        w->at.w = task->w = 1.0f;
        w->u = 645.74995f;
        w->v = 0.9999999f;
        w->sx = RANDOM(WIDTH_RANGE) + WIDTH_LEAST;
        w->sy = RANDOM(HEIGHT_RANGE) + HEIGHT_LEAST;
        w->sz = g_stage_effect_depth * 1.2f;
        w->ta_list = 2;
        w->reload_view = 1;
        w->on_ground = 1;
        w->odd = rand() & 1;
        w->wide_uvs = 0;
        w->frame = 0;
        w->packet = &w->own;
        w->frames = tex1;
        w->fade_ease = 1;
        w->own.parameter = SC_PVR_TA_SPRITE_STRIPS_2;
        w->own.isp = SC_PVR_ISP_SPRITE;
        w->own.tsp = boss->skin1.texture->param | SC_PVR_TSP_ADD;
        w->own.texture = boss->skin1.mode;
        w->own.color = w->color0 = 0xa8ffb0d0;
        w->own.offset = 0;
        w->rate = RANDOM(FLAME_RATE_RANGE) + 0.55f;
        w->time = rand_lfsr_unit() * 66.0f;
        w->depth = 0.125f;
        w->flicker = RANDOM(1.0f);
        place++;
    }

    /* N-Fire3 */
    if (stage_get_effect_load() < 1.0f) {
        place = p_save;
        n = n_save;
        while (n-- > 1) {
            LampWork *w;
            task = task_create(SC_TASK_KIND_SPRITE, 1, stage_flame33_flicker_update,
                               k_task_name_fire_cavern_flame3);
            w = (LampWork *)(task + 1);
            task->index = idx++;
            x = place->x;
            y = place->y;
            z = place->z;
            w->at.x = task->x = x;
            w->at.y = task->y = y + 0.5f;
            w->at.z = task->z = z;
            w->at.w = task->w = 1.0f;
            w->u = 953.2499f;
            w->v = -0.9999999f;
            w->sx = RANDOM(WIDTH_RANGE) + WIDTH_LEAST;
            w->sy = RANDOM(HEIGHT_RANGE) + HEIGHT_LEAST;
            w->sz = g_stage_effect_depth * 1.5f;
            w->ta_list = 2;
            w->reload_view = 1;
            w->on_ground = 1;
            w->odd = rand() & 1;
            w->wide_uvs = 0;
            w->frame = 0;
            w->packet = &w->own;
            w->frames = tex0;
            w->fade_ease = 1;
            w->own.parameter = SC_PVR_TA_SPRITE_STRIPS_2;
            w->own.isp = SC_PVR_ISP_SPRITE;
            w->own.tsp = boss->skin0.texture->param | SC_PVR_TSP_ADD;
            w->own.texture = boss->skin0.mode;
            w->own.color = w->color0 = 0x1efff0e7;
            w->own.offset = 0;
            w->rate = RANDOM(FLAME_RATE_RANGE_SMALL) + 0.79f;
            w->time = rand_lfsr_unit() * 66.0f;
            w->depth = 0.125f;
            w->flicker = RANDOM(1.0f);
            place++;
        }
    }

    /* N-Fire4 */
    {
        place = p_plus5;
        n = n_save;
        while (n-- > 1) {
            LampWork *w;
            task = task_create(SC_TASK_KIND_SPRITE, 1, stage_flame33_flicker_update,
                               k_task_name_fire_cavern_flame4);
            w = (LampWork *)(task + 1);
            task->index = idx++;
            x = place->x;
            y = place->y;
            z = place->z;
            task->x = x;
            w->at.x = x;
            task->y = y;
            w->at.y = y;
            w->at.z = task->z = z;
            w->at.w = task->w = 1.0f;
            w->u = 553.49995f;
            w->v = -0.9999999f;
            w->sx = RANDOM(WIDTH_RANGE) + WIDTH_LEAST;
            w->sy = RANDOM(HEIGHT_RANGE) + HEIGHT_LEAST;
            w->sz = g_stage_effect_depth;
            w->ta_list = 2;
            w->reload_view = 1;
            w->on_ground = 1;
            w->odd = rand() & 1;
            w->wide_uvs = 0;
            w->frame = 0;
            w->packet = &w->own;
            w->frames = tex0;
            w->fade_ease = 1;
            w->own.parameter = SC_PVR_TA_SPRITE_STRIPS_2;
            w->own.isp = SC_PVR_ISP_SPRITE;
            w->own.tsp = boss->skin0.texture->param | SC_PVR_TSP_ADD;
            w->own.texture = boss->skin0.mode;
            w->own.color = w->color0 = FIRE_COLOR;
            w->own.offset = 0x00282820;
            w->rate = RANDOM(FLAME_RATE_RANGE_SMALL) + 0.55f;
            w->time = rand_lfsr_unit() * 66.0f;
            w->depth = 0.125f;
            w->flicker = RANDOM(1.0f);
            place++;
        }
    }

    /* PertBoss */
    {
        place = p_save;
        n = n_save;
        while (n-- > 1) {
            FireInit *f;
            task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, fire_spark_emitter_update,
                               k_task_name_fire_spark_emitter);
            f = (FireInit *)(task + 1);
            f->most = (int)((1.0f - stage_get_effect_load() * SPARKS_LOAD_SHARE) * SPARKS_MOST);
            f->at = *place;
            f->head.parameter = SC_PVR_TA_SPRITE_STRIPS_2;
            f->head.isp = SC_PVR_ISP_SPRITE;
            f->head.tsp = boss->skin2.texture->param | SC_PVR_TSP_ADD;
            f->head.texture = boss->skin2.mode;
            f->head.color = 0x0fffffff;
            f->head.offset = 0;
            place++;
        }
    }

    /* S-Fire2 (1st) */
    {
        place = g_stage_position_list;
        x = place->x;
        y = place->y;
        z = place->z;
        while (!ring_is_outside(x, z)) {
            LampWork *w;
            task = task_create(SC_TASK_KIND_SPRITE, 1, stage_lamp_glow_on_joint_update,
                               k_task_name_stage_lamp_glow);
            w = (LampWork *)(task + 1);
            w->at.x = x;
            w->at.y = y + -0.1f;
            w->at.z = z;
            w->at.w = 1.0f;
            w->u = 430.49995f;
            w->v = 0.69999995f;
            w->sx = RANDOM(WIDTH_RANGE) + WIDTH_LEAST;
            w->sy = RANDOM(HEIGHT_RANGE) + HEIGHT_LEAST;
            w->sz = 1.0f;
            w->ta_list = 2;
            w->reload_view = 1;
            w->on_ground = 1;
            w->odd = rand() & 1;
            w->wide_uvs = 0;
            w->frame = 0;
            w->packet = &w->own;
            w->frames = tex1;
            w->fade_ease = 1;
            w->own.parameter = SC_PVR_TA_SPRITE_STRIPS_2;
            w->own.isp = SC_PVR_ISP_SPRITE;
            w->own.tsp = boss->skin1.texture->param | SC_PVR_TSP_ADD;
            w->own.texture = boss->skin1.mode;
            w->own.color = w->color0 = 0x83ffd8d8;
            w->own.offset = 0;
            w->rate = RANDOM(FLAME_RATE_RANGE) + 0.3f;
            w->time = rand_lfsr_unit() * 32.0f;
            w->depth = 0.1f;
            w->flicker = rand_lfsr_unit();
            place++;
            x = place->x;
            y = place->y;
            z = place->z;
        }
    }

    /* S-Fire2 (2nd / reflection) */
    if (stage_get_effect_load() < 2.0f) {
        place = g_stage_position_list;
        base =
            texture_create_uv_grid(&tex2, base, TEX2_COUNT, TEX2_CELL_WIDTH, TEX2_CELL_HEIGHT, 0, 0,
                                   TEX2_COLUMNS, TEX2_SHEET_WIDTH, TEX2_SHEET_HEIGHT, 0, 0, 0);
        x = place->x;
        y = place->y;
        z = place->z;
        while (!ring_is_outside(x, z)) {
            LampWork *w;
            task = task_create(SC_TASK_KIND_SPRITE_FACING, 1, stage_lamp_glow_on_joint_update,
                               k_task_name_stage_lamp_glow);
            w = (LampWork *)(task + 1);
            w->at.x = x;
            w->at.y = -10.8f - y;
            w->at.z = z;
            w->at.w = 1.0f;
            w->u = 245.99997f;
            w->v = 122.99999f;
            w->sx = RANDOM(WIDTH_RANGE) + WIDTH_LEAST;
            w->sy = RANDOM(HEIGHT_RANGE) + HEIGHT_LEAST;
            w->sz = 1.0f;
            w->ta_list = 2;
            w->reload_view = 1;
            w->on_ground = 1;
            w->odd = (rand() & 1) | 2;
            w->wide_uvs = 0;
            w->frame = 0;
            w->packet = &w->own;
            w->frames = tex1;
            w->fade_ease = 1;
            w->own.parameter = SC_PVR_TA_SPRITE_STRIPS_2;
            w->own.isp = SC_PVR_ISP_SPRITE;
            w->own.tsp = boss->skin1.texture->param | SC_PVR_TSP_ADD_UNSMOOTHED;
            w->own.texture = boss->skin1.mode;
            w->own.color = w->color0 = FIRE_COLOR;
            if (0) {
                *vp = SC_PVR_TSP_ADD_UNSMOOTHED;
            } /* SHC regalloc barrier */
            w->own.offset = 0;
            w->rate = RANDOM(FLAME_RATE_RANGE) + 0.35f;
            w->time = rand_lfsr_unit() * 32.0f;
            w->depth = 0.25f;
            w->flicker = rand_lfsr_unit();
            place++;
            x = place->x;
            y = place->y;
            z = place->z;
        }
    }

    base = (int)water_shine_create(file, base);
    base = stage_objects_create(base, g_stage_fire_cavern_objects);
    boss->end_mem = base;
    g_task_current = 0;
    sub = archive_get_entry(file, 0);
    math_sin_turns(0.4f);
    sine = math_sin_turns(0.03f);
    cosine = math_get_last_cos();
    sine *= SINE_KEEP;
    cosine *= COSINE_KEEP;
    water_create(sub, WATER_FIRST_TEXTURE, WATER_FRAMES, sine, cosine, WATER_STEP, WATER_RANGE,
                 WATER_RATE, -1.25f, WATER_BLEND, water_scrolling_sheet_update);
    palette_shift_from_color(FIRE_CAVERN_PALETTE_START, FIRE_CAVERN_PALETTE_COLORS,
                             PALETTE_SHIFT_LEVEL, FIRE_CAVERN_PALETTE_SHIFT_COLOR);
    g_task_prewarming = 1;
    task_run_all();
    g_task_prewarming = 0;
    task = task_create(SC_TASK_KIND_NO_DRAW, 1, stage_fire_cavern_palette_blink,
                       k_task_name_fire_cavern_palette_blink);
    pf = (float *)(task + 1);
    pf[0] = RANDOM(1.0f);
    pf[1] = RANDOM(1.0f);
    return boss->end_mem;
}
