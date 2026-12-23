/* @unit 8c083ae0-8c086140 @fill NOP:00 -round=zero -speed */
#include "game/stage_task.h"
struct ImagePair_s; struct BoatOwners_s; 
  

typedef struct { float x, y, z, w; } Vec4;
typedef struct { int unk_00[12]; int format; } Texture;
typedef struct { Texture *texture; int address; } Image;
typedef struct { Task *task; } Owner;
typedef struct { Owner *entry[1]; } Owners;
typedef struct { int unk_00[4]; } Spec;
typedef struct { int unk_00[6]; } Shape;
typedef struct FireSpread_s {
    float pitch, yaw, reach;
    float reach_more, pitch_more, yaw_more;
} FireSpread;

typedef struct {
    int unk_000[3];
    short ta_list;
    char rotation_mode, fade_ease;
    char point_count, own_uvs, own_points, shadow_alpha;
    void *header;                   /* 0x14 */
    int color;
    int offset_color;
    int unk_020[4];
    Vec4 *corner;                   /* 0x30 */
    int unk_034;
    float depth_scale;
    int unk_03C[15];
    unsigned int parameter;           /* polygon header */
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
typedef struct { char unk_000000[0x17AFE0]; char area[32]; } Memory;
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
extern int texture_create_uv_grid(unsigned int *out, int memory, int count, int a, int b, int c, int d, int e,
                        int w, int h, int x, int y, int both);
void gunner_create(Vec4 *place, void *images, void *owners, int index, float rest, void *spread, char *look);
void archer_create(void *owner, register void *surfaces, void *table, register int index, float scale, void *shape, int look, int look2);
extern float math_sin_turns(float);
extern float math_get_last_cos(void);
extern void water_create(int, int, int, float, float, float, float, float, float, int, int);
extern void palette_load(unsigned short *, int, int, int);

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
        next = task_create(4, 1, boat_shadow_update, k_task_name_boat_shadow);
        next->callbacks[1] = (int)boat_shadow_update;
        work = (Effect *)(1 + next);
        work->ta_list = 2;
        work->point_count = 4;
        work->own_uvs = 0;
        work->rotation_mode = 0;
        work->own_points = 1;
        work->header = &work->parameter;
        work->color = 0xFF666666;
        work->offset_color = 0;
        source = i == 0 || 2 == i ? &image[6] : &image[5];
        work->parameter = 0x80880009;
        work->isp = 0xCA400000;
        work->tsp = 0xC91A0C0 | source->texture->format;
        work->texture = source->address;
        work->size = size;
        work->phase_a = RANDOM(1.0f);
        work->phase_b = RANDOM(1.0f);
        work->phase_c = RANDOM(1.0f);
        centre = corner + 4; x = centre->x;
        centre = corner; corner++;
        x = centre->x; y = centre->y; z = centre->z;
        work->corner = corner;
        next->pos.x = x; next->pos.y = y; next->pos.z = z;
        next->pos_w = 1.0f;
        for (j = 0; 4 > j; j++) { corner->x -= x; corner->y -= y; corner->z -= z; corner->w = 1.0f; corner++; }
        if (0) next->pos.x = x; /* SHC regalloc barrier */
        work->depth_scale = g_stage_effect_depth * 1.05f;
    }
}

int boats_create_winter(int memory, int file)
{
    Task *task;
    void *work;
    Image image[8];
    Owner **owner;
    register int i;

    for (i = 5; i < 7; i++)
        texture_load_pal4(archive_get_entry(file, i), 1, 23, &image[i], g_work_ram->area);
    task = task_create(0, 1, boat_group_task, k_task_name_boat_group);
    work = task + 1;
    owner = work;
    g_task_current = task;
    memory = stage_objects_create(memory, g_stage_takamatsu_castle_boats);
    memory = task_reserve_model_list(2 * g_stage_object_count, memory);
    g_task_prewarming = 1;
    task_run_all();
    g_task_prewarming = 0;
    boat_shadows_create(24.0f, owner, image);
    g_task_current = 0;
    return memory;
}

int stage_takamatsu_castle_setup(int memory, int file)
{
    Task *task;
    Owner **owner;
    Image image[8];
    unsigned short pal[16];
    unsigned int p1, p2;
    int i;
    float s, c, t;

    texture_free_stage_pages();
    for (i = 1; i < 7; i++) {
        int kind = i + 18;
        if (kind >= 24) kind = 23;
        texture_load_pal4(archive_get_entry(file, i), 1, kind, &image[i], g_work_ram->area);
    }
    wind_init_diagonal();
    memory = task_pool_init(memory, (unsigned int)(-(stage_get_effect_load() * 25.0f) + 195.0f));
    if (0U) { ((volatile int*)image)[0] = 23; } /* SHC regalloc barrier */
    task = task_create(0, 1, boat_group_task, k_task_name_boat_group);
    owner = (Owner **)(task + 1);
    g_task_current = task;
    memory = stage_objects_create(memory, g_stage_takamatsu_castle_boats);
    memory = task_reserve_model_list(2 * g_stage_object_count, memory);
    g_task_prewarming = 1;
    task_run_all();
    g_task_prewarming = 0;
    boat_shadows_create(72.0f, owner, image);
    g_task_current = 0;
    memory = texture_create_uv_grid(&p1, memory, 32, 64, 64, 0, 0, 4, 256, 512, 0, 0, 0);
    memory = texture_create_uv_grid(&p2, memory, 4, 20, 16, 4, 0, 2, 64, 64, 6, 0, 0);
    gunner_create((Vec4 *)g_gunner_position_a, image, owner, 0, 120.0f, g_gunner_timing_a, (char *)p1);
    gunner_create((Vec4 *)g_gunner_position_b, image, owner, 2, 120.0f, g_gunner_timing_b, (char *)p1);
    archer_create(&g_archer_positions[0], image, owner, 0, 22.0f, &g_archer_timings[0], p1, p2);
    archer_create(&g_archer_positions[1], image, owner, 1, 21.0f, &g_archer_timings[1], p1, p2);
    archer_create(&g_archer_positions[2], image, owner, 2, 24.0f, &g_archer_timings[2], p1, p2);
    archer_create(&g_archer_positions[3], image, owner, 3, 20.0f, &g_archer_timings[3], p1, p2);
    archer_create(&g_archer_positions[4], image, owner, 4, 23.0f, &g_archer_timings[4], p1, p2);
    archive_get_entry(file, 0);
    s = math_sin_turns(0.1f);
    c = math_get_last_cos();
    s *= 0.0f;
    c *= 0.0f;
    water_create(archive_get_entry(file, 0), 70, 16, s, c, 0.5f, 0.1f, 0.02f, -0.5f, 0x20000000, 0);
    {
        unsigned int *src = g_takamatsu_castle_source_palette;
        unsigned short *dst = pal;
        float r, g, b;
        for (i = 16; i > 0; i--) {
            unsigned int col = *src++;
            unsigned int a = col & 0x8000;
            unsigned int v;
            r = (col >> 10) & 31;
            g = (col >> 5) & 31;
            b = col & 31;
            r *= 0.0152580636f;
            g *= 0.021451611f;
            b *= 0.0075161285f;
            r += g + b;
            if (r > 1.0f) r = 1.0f;
            v = (unsigned int)(r * 31.0f);
            *dst++ = (unsigned short)(a | (v << 10) | (v << 5) | v);
        }
    }
    palette_load(pal, 0x190, 16, 0);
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
    } colour;                       /* 0x54 */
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

typedef struct { int unk_00[12], format; } ShellTexture;
typedef struct {
    int unk_000[16];
    int uvs;
    int unk_044[3];
    ShellTexture *texture;
    int tcw;
} Source;

extern void *g_task_current_work;
extern int g_task_paused;
extern float rand_lfsr_unit(void);        /* random, 0 to 1 */
extern float math_hypot_2d(float x, float z);
extern void task_destroy(Task *task, int mode);
#undef RANDOM
#define RANDOM(range) ((rand() & 0x7FFF) * ((range) / 32767.0f))
extern char k_task_name_cannon_shell_trail[];

void projectile_water_splash_update(void)
{
    Task *task = g_task_current;
    ShellEffect *work = ((ShellEffect *)g_task_current_work);
    float frame, shade;
    int count;

    work->stretch_x += 0.003f;
    work->stretch_y += 0.003f;
    frame = work->time;
    frame += work->rate + rand_lfsr_unit() * 0.17f;
    count = frame;
    if (count >= 32) {
        task_destroy(task, 0);
        return;
    }
    work->time = frame;
    work->frame = count;
    work->rate *= 0.99f;
    shade = math_sin_turns(0.1f + frame * 0.0125f);
    if (shade > 1.0f)
        shade = 1.0f;
    work->colour.part[3] = shade * 255.0f;
}

void cannon_shell_trail_update(void)
{
    Task *task = g_task_current; ShellEffect *work = ((ShellEffect *)g_task_current_work);
    Task *parent = task->parent;
    Task *next;
    ShellEffect *copy; int mode = 2;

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
            task->wait = 3;
            task->state = mode;
        }
        if (work->colour.part[3] > 4)
            work->colour.part[3] -= 2;
    } else
        work->colour.c.alpha = work->colour.c.alpha * 0.7f;
    if (!task->children && task->depth < 4) {
        next = task_create(2, 1, cannon_shell_trail_update, k_task_name_cannon_shell_trail);
        if (next) {
            copy = (ShellEffect *)(next + 1);
            *copy = *work;
            next->pos_w = 1.0f;
            copy->speed.x = task->pos.x;
            copy->speed.y = task->pos.y;
            copy->speed.z = task->pos.z;
            copy->colour.part[3] -= 48;
            copy->depth_scale *= 0.98f;
            next->id = g_task_paused ? mode : 0;
        }
    }
}

void cannon_shell_update(void)
{
    Task *task = g_task_current;
    ShellEffect *work = ((ShellEffect *)g_task_current_work);
    Task *next, *owner;
    ShellEffect *copy;
    Source *source;
    float x, y, z, amount;

    if (!task->frames) {
        next = task_create(2, 1, cannon_shell_trail_update, k_task_name_cannon_shell_trail);
        if (next) {
            copy = (ShellEffect *)(next + 1);
            *copy = *work;
            next->pos_w = 1.0f;
            copy->speed.x = task->pos.x;
            copy->speed.y = task->pos.y;
            copy->speed.z = task->pos.z;
            copy->colour.part[3] = 136;
            copy->depth_scale *= 0.98f;
            if (g_task_paused)
                next->id = 2;
            else
                next->id = 0;
        }
    }
    task->frames++;
    if (-27.0f + math_hypot_2d(task->pos.x, task->pos.z) * 0.02f > task->pos.y) {
        owner = task->parent;
        source = (Source *)(owner + 1);
        amount = 6666.0f + RANDOM(1357.0f);
        task->id = 1;
        task->callbacks[0] = (int)projectile_water_splash_update;
        work->uvs = source->uvs;
        work->width = amount * 0.615f;
        work->height = amount * 0.001f;
        work->tsp = source->texture->format;
        work->texture = source->tcw;
        work->colour.all = 0xFF687860;
        work->rate = 0.3f + RANDOM(0.1f);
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
        y -= 0.10616665f;
        work->drift_x *= 0.9f;
        work->drift_z *= 0.9f;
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
    Vec4 pos;                               /* 0x20 */
    int unk_30[4];
} ArrowTask;
typedef struct { int unk_00[12], format; } ArrowTexture;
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
    int *draw;                              /* 0x3C */
    int image;
    int ta0, ta1, ta2, ta3;                 /* 0x44 */
    int color, offset_color;
    int unk_5C[10];
    float time, rate;                       /* 0x84 */
} Splash;
typedef struct {
    float tilt;
    int unk_04;
    float roll;                             /* 0x08 */
    int unk_0C[3];
    char unk_18, unk_19, unk_1A;
    unsigned char alpha;                    /* 0x1B */
    int unk_1C[3];
    float near;                             /* 0x28 */
    int unk_2C[21];
    int flags;                              /* 0x80 */
    int unk_84[5];
    Vec3 speed;                             /* 0x98 */
    int unk_A4;
    Vec3 wind;                              /* 0xA8 */
} ArrowWork;


extern float math_floor(float angle);
extern float math_atan2_turns(float y, float x);

/* A flake that falls until it meets the ground, where it turns into a splash. */
void arrow_update(void)
{
    ArrowTask *task = ((ArrowTask *)g_task_current);
    ArrowWork *f = ((ArrowWork *)g_task_current_work);

    if (-(math_hypot_2d(task->pos.x, task->pos.z) * 0.09f) + -1.0f > task->pos.y) {
        ArrowSource *from = (ArrowSource *)(task->parent + 1);
        Splash *d = (Splash *)(task + 1);
        int *p;
        int i;
        float size;

        task->pos.x += f->speed.x * 3.0f;
        task->pos.z += f->speed.z * 3.0f;
        p = (int *)d;
        for (i = 0; i < 8; i++) *p++ = 0;
        size = (rand() & 0x7fff) * 0.0016785181f + 475.0f;
        task->id = 1;
        task->run = projectile_water_splash_update;
        task->draw = 0;
        d->sx = size * 0.615f;
        d->sy = size * 0.001f;
        d->stretch_x = 1.0f;
        d->stretch_y = 1.0f;
        d->depth_scale = 1.0f;
        d->kind = 2;
        d->reload_view = 1;
        d->on_ground = 0;
        d->turn = rand() & 1;
        d->wide_uvs = 0;
        d->fade_ease = 0;
        d->frame = 0;
        d->draw = &d->ta0;
        d->image = from->uvs;
        d->ta0 = 0xa0840009;
        d->ta1 = 0xca400000;
        d->ta2 = from->texture->format;
        d->ta3 = from->tcw;
        d->color = 0xff1b4927;
        d->offset_color = 0;
        d->rate = (rand() & 0x7fff) * 0.0000045777761f + 0.65f;
        d->time = 0.0f;
    } else {
        float z, y, x;
        float a, k, turn, wx;

falls:                                  /* makes SHC pick its scratch registers afresh */
        x = f->speed.x;
        y = f->speed.y;
        a = z = f->speed.z;
        a *= 100.0f;
        a -= math_floor(a);
        f->roll = math_sin_turns(a) * 0.0315f;
        k = rand_lfsr_unit() * 0.07f + 0.95f;
        turn = (k + -0.4f) * 0.000765f;
        f->tilt = math_atan2_turns(y, z) + turn;
        task->pos.x += x * k;
        task->pos.y += y * k + turn;
        task->pos.z += z * k;
        wx = f->wind.x;
        z += f->wind.z;
        x += wx;
        y -= 0.0051449985f;
        if (-0.012999999f > wx) {
            f->wind.x *= 0.99f;
            f->wind.z *= 0.99f;
        }
        f->speed.x = x;
        f->speed.y = y;
        f->speed.z = z;
        f->alpha = (int)(math_sin_turns(y * 10.0f) * 24.0f + 220.0f);
        if (f->near > 50.0f) f->flags |= 0x1000;
        else f->flags &= ~0x1000;
    }
}

/* === 8c084d80 === */

typedef struct GunnerTask {
    struct GunnerTask *next, *prev, *parent;
    short children, depth;              /* 0x0C */
    short id, life;                     /* 0x10 */
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec3 pos;                           /* 0x20 */
    float w;
    int unk_30[2];
    unsigned unk_38;
    int seed;
} GunnerTask;

typedef struct { int unk_00[12]; int format; } GunnerImage;



extern void math_vec3_normalize(Vec4 *v);
extern char k_task_name_cannon_shell[], k_task_name_arrow_flame_wisp[], g_effect_full_uvs[];
extern unsigned g_task_active_count, g_task_capacity;
extern char k_task_name_arrow[], k_task_name_arrow_flame[], k_task_name_gun_smoke[], k_task_name_gunner[], g_arrow_points[], g_smoke_images_a[];
extern char g_view_matrix[], g_vec4_origin[];
extern float rand_lcg_unit(void);
extern int texture_get_size_code(int size);
extern void math_load_matrix_and_translate(void *work, void *data);

typedef struct {                        /* how the caller wants the fire */
    Vec4 *place;
    int unk_04[4];
    FireSpread spread;                      /* 0x14 */
    GunnerTask *owner;                        /* 0x2C */
    float rest, time, heat;             /* 0x30 */
    float power;                        /* 0x3C */
    char *look;
    char *look2;
    GunnerImage *image, *image2;              /* 0x48 */
    GunnerImage *image3, *image4;             /* 0x50 */
    GunnerImage *image5, *image6;             /* 0x58 */
    int life;                           /* 0x60 */
} GunnerWork;
typedef struct {
    int unk_000[8];
    float width, height, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, flip;
    short wide_uvs, frame;
    void *draw;                         /* 0x3C */
    char *look;
    int ta0, ta1, ta2, ta3;             /* 0x44 */
    int color, offset_color;                 /* 0x54 */
    int unk_05C[2];
    float x, y, z, w;                   /* 0x64 */
    Vec4 step;                          /* 0x74 */
} Fire;
typedef struct { int word[30]; } SmokeLook;
typedef struct {
    int unk_000[2];
    float small;                        /* 0x08 */
    int unk_00C[5];
    float base_width, base_height;
    float width, height;                /* 0x28 */
    float depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    short frame;
    void *draw;                         /* 0x3C */
    char *look;
    int ta0, ta1, ta2, ta3;             /* 0x44 */
    unsigned char blue, green, red, alpha;      /* 0x54 */
    int offset_color, unk_05C[2];
    GunnerTask *task;                         /* 0x64 */
    Fire *flame;
    float phase;                        /* 0x6C */
    int unk_070, life;
} Smoke;
typedef struct {                        /* work of the task a fire hangs on */
    int unk_00[2];
    float matrix[16];                   /* 0x08 */
    int unk_48[4];
    float height;                       /* 0x58 */
    int unk_5C[9];
    float glow;                         /* 0x80 */
    float x, y, z;
} BoatWork;
typedef struct {
    float x, y, z;
    short ta_list;
    char rotation_mode, fade_ease, point_count, own_uvs, own_points, shadow_alpha;
    int *ta;                            /* 0x14 */
    int color;
    int unk_1C[5];
    void *shape;                        /* 0x30 */
    int unk_34[17];
    int ta0, ta1, ta2, ta3;             /* 0x78 */
    int unk_88[4];
    Vec4 way, step;                     /* 0x98 */
} Torch;
typedef struct {
    int unk_000[8];
    float width, height, stretch_x, stretch_y, depth_scale;
    char kind, reload_view, on_ground, turn;
    char wide_uvs, fade_ease;
    short frame;
    int *ta;                            /* 0x3C */
    char *look;
    int ta0, ta1, ta2, ta3;             /* 0x44 */
    unsigned char blue, green, red, alpha;      /* 0x54 */
    int offset_color, unk_05C[2];
    float x, y, z;                      /* 0x64 */
    float time, rate, grow;             /* 0x70 */
} Spark;
typedef struct { int unk_00[3]; int width, height; int unk_14[2]; unsigned address; } FormatTexture;
typedef struct ImagePair_s { GunnerImage *image; GunnerImage *second; } ImagePair;
typedef struct BoatOwners_s { GunnerTask *task[1]; } BoatOwners;


extern FormatTexture g_effect_smoke_texture;
#undef RANDOM
#define RANDOM(low, range) ((low) + (rand() & 0x7FFF) * ((range) / 32767.0f))
#define CHANCE(low, range) ((low) + rand_lfsr_unit() * (range))

/* Lights the fire: a flame that rises from `from`, leaning a random way. */
void gunner_fire_shell(GunnerTask *from, GunnerWork *hearth)
{
    float s2, c2, c1, s1;
    Vec4 v;
    GunnerTask *task = (GunnerTask *)task_create(2, 1, cannon_shell_update, k_task_name_cannon_shell);
    Fire *fire;
    float reach, pitch, yaw;

    if (!task) return;
    fire = (Fire *)(task + 1);
    task->pos.x = from->pos.x;
    task->pos.y = from->pos.y;
    task->pos.z = from->pos.z;
    task->w = 1.0f;
    hearth->power = 4.0f;
    fire->width = 758.90992f;
    fire->height = 758.90992f;
    fire->stretch_x = 1.0f;
    fire->stretch_y = 1.0f;
    fire->depth_scale = g_stage_effect_depth;
    fire->kind = 2;
    fire->frame = 0;
    fire->draw = (void *)&((Fire *)0)->ta0;
    fire->look = g_effect_full_uvs;
    fire->ta0 = 0xa0840009;
    fire->ta1 = 0xca400000;
    fire->ta2 = hearth->image->format;
    fire->ta3 = (int)hearth->image2;
    fire->color = 0xffe8e8e8;
    reach = hearth->spread.reach + math_sin_turns((rand() & 0x7FFF) * 0.00003051851f) * hearth->spread.reach_more;
    pitch = hearth->spread.pitch + math_sin_turns((rand() & 0x7FFF) * 0.00003051851f) * hearth->spread.pitch_more;
    yaw = hearth->spread.yaw + math_sin_turns((rand() & 0x7FFF) * 0.00003051851f) * hearth->spread.yaw_more;
    fsca((int)(yaw * 65535.0f), &s1, &c1);
    fsca((int)(pitch * 65535.0f), &s2, &c2);
    v.x = s2 * c1 * reach; v.z = c2 * c1 * reach; v.y = s1 * reach; v.w = 0.0f;
    ftrv((float *)&v, (float *)&fire->x);
    fire->step.x = fire->x;
    fire->step.y = 0.0f;
    fire->step.z = fire->z;
    fire->step.w = 0.0f;
    math_vec3_normalize(&fire->step);
    fire->step.x *= -0.016666666f;
    fire->step.z *= -0.016666666f;
}

/* A wisp of smoke: it shrinks as it drifts and goes. */
void arrow_flame_wisp_update(void)
{
    GunnerTask *task = ((GunnerTask *)g_task_current);
    Smoke *work = g_task_current_work;
    float phase;
    int frame;

    work->width = work->height = work->width - rand_lfsr_unit() * 0.00765f + -0.0019f;
    if (work->small < 0.009f || work->width < 0.002f) {
        task_destroy((Task *)(task), 0);
        return;
    }
    switch (task->seed & 3) {
    case 0: task->pos.x += -0.02f + rand_lfsr_unit() * 0.13f; break;
    case 1: task->pos.x -= -0.02f + rand_lfsr_unit() * 0.13f; break;
    case 2: task->pos.x += rand_lfsr_unit() * 0.04f; break;
    case 3: task->pos.x -= rand_lfsr_unit() * 0.04f; break;
    }
    if (task->seed & 32) task->pos.z += rand_lfsr_unit() * 0.05f;
    else task->pos.z -= rand_lfsr_unit() * 0.05f;
    task->pos.y += rand_lfsr_unit() * 0.045f + -0.008f;
    phase = work->phase;
    phase += rand_lfsr_unit() * 0.123f + 0.3f;
    frame = phase;
    if (frame >= 4) {
        frame = 0;
        phase -= 4.0f;
        work->turn = rand() & 3;
    }
    work->alpha = (math_sin_turns(phase) + 1.0f) * 96.0f + 63.0f;
    work->phase = phase;
    work->frame = frame;
}

/* The glow on a flame; now and then a wisp of smoke comes off it. */
void arrow_flame_update(void)
{
    GunnerTask *task = ((GunnerTask *)g_task_current); Smoke *work = g_task_current_work;
    int frame; float phase; Smoke *smoke; GunnerTask *wisp;

    if (work->task->id != 4) {
        task_destroy((Task *)(task), 0);
        return;
    }
    if (work->flame->stretch_x > 0.0f) task->id = 2;
    else task->id = 0;
    phase = work->phase;
    phase += rand_lfsr_unit() * 0.123f + 0.3f;
    frame = (int)phase;
    if (frame >= 4) {
        frame = 0;
        phase -= 4.0f;
    }
    work->alpha = (math_sin_turns(phase) + 1.0f) * 96.0f + 63.0f;
    work->phase = phase; work->frame = frame;
    if (task->children < work->life && task->id == 2 && (rand() & 15) < 6 && g_task_capacity - g_task_active_count > 40) {
        g_task_current = (Task *)(task->parent->parent);
        wisp = (GunnerTask *)task_create(2, 0, arrow_flame_wisp_update, k_task_name_arrow_flame_wisp);
        if (wisp) {
            smoke = (Smoke *)(wisp + 1);
            wisp->pos.x = work->task->pos.x + (rand() & 0x7FFF) * 0.000009155553f + -0.15f;
            wisp->pos.y = work->task->pos.y + rand_lfsr_unit() * 0.2f;
            wisp->pos.z = work->task->pos.z - (rand() & 0x7FFF) * 0.000009155553f + -0.2f;
            wisp->w = 1.0f;
            *(SmokeLook *)smoke = *(SmokeLook *)work;
            smoke->width = 0.35f; smoke->height = 0.35f;
            smoke->reload_view = 1;
            wisp->seed = rand();
        }
        g_task_current = (Task *)(task);
    }
}

typedef struct { GunnerTask task; BoatWork work; } BoatSlot;

/* Lights a torch: a flame that leans a random way, and the glow on it. */
void archer_fire_arrow(GunnerTask *from, GunnerWork *hearth)
{
    float s2, c2, c1, s1;
    Vec4 v;
    GunnerTask *task = (GunnerTask *)task_create(4, 1, arrow_update, k_task_name_arrow);
    Torch *fire;
    BoatWork *owner;
    GunnerTask *top;
    Smoke *smoke;
    GunnerTask *glow, *old;
    float reach, pitch, yaw;

    if (!task) return;
    fire = (Torch *)(task + 1);
    task->pos.x = from->pos.x;
    task->pos.y = from->pos.y;
    task->pos.z = from->pos.z;
    task->w = 1.0f;
    
    hearth->power = 3.0f;
    owner = &((BoatSlot *)hearth->owner)->work;
    fire->ta_list = 2;
    
    fire->rotation_mode = 2;
    
    fire->point_count = 4;
    fire->own_uvs = 0;
    fire->own_points = 1;
    fire->color = 0xffe8e8e8;
    fire->ta = &fire->ta0;
    fire->shape = g_arrow_points;
    fire->ta0 = 0x80880009;
    fire->ta1 = 0xca400000;
    fire->ta2 = hearth->image->format;
    fire->ta3 = (int)hearth->image2;
    reach = hearth->spread.reach + math_sin_turns((rand() & 0x7FFF) * 0.00003051851f) * hearth->spread.reach_more;
    pitch = hearth->spread.pitch + math_sin_turns((rand() & 0x7FFF) * 0.00003051851f) * hearth->spread.pitch_more;
    yaw = hearth->spread.yaw + math_sin_turns((rand() & 0x7FFF) * 0.00003051851f) * hearth->spread.yaw_more;
    fire->x = yaw;
    fire->y = pitch - owner->height;
    fire->z = 0.0f;
    fsca((int)(yaw * 65535.0f), &s1, &c1);
    fsca((int)(pitch * 65535.0f), &s2, &c2);
    v.x = s2 * c1 * reach; v.z = c2 * c1 * reach; v.y = s1 * reach; v.w = 0.0f;
    ftrv((float *)&v, (float *)&fire->way);
    fire->step.x = fire->way.x;
    fire->step.y = 0.0f;
    fire->step.z = fire->way.z;
    fire->step.w = 0.0f;
    math_vec3_normalize(&fire->step);
    fire->step.x *= -0.0021666666f;
    fire->step.z *= -0.0021666666f;
    old = ((GunnerTask *)g_task_current);
    g_task_current = (Task *)(task);
    glow = (GunnerTask *)task_create(2, 1, arrow_flame_update, k_task_name_arrow_flame);
    if (glow) {
        smoke = (Smoke *)(glow + 1);
        glow->pos.x = 0.0f;
        glow->pos.y = -0.1f;
        glow->pos.z = -1.0f;
        glow->w = 1.0f;
        smoke->base_width = 245.99997f;
        smoke->base_height = 245.99997f;
        smoke->width = 1.0f;
        smoke->height = 1.0f;
        smoke->depth_scale = 1.1f;
        smoke->kind = 2;
        smoke->turn = rand() & 3;
        smoke->fade_ease = 1;
        smoke->draw = (void *)&((Smoke *)0)->ta0;
        smoke->look = hearth->look2;
        smoke->ta0 = 0xa0840009;
        smoke->ta1 = 0xca400000;
        smoke->ta2 = hearth->image5->format;
        smoke->ta3 = (int)hearth->image6;
        *(int *)&smoke->blue = -1;
        smoke->offset_color = 0;
        smoke->phase = (rand() & 0x7FFF) * (4.0f / 32767.0f);
        smoke->life = hearth->life;
        smoke->task = task;
        smoke->flame = (Fire *)fire;
    }
    g_task_current = (Task *)(old);
}

/* A spark: it grows, slows down and fades. */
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
    left *= 0.0625f;
    work->red = left * 85.0f;
    work->green = left * 102.0f;
    work->blue = left * 136.0f;
    work->stretch_x += work->grow;
    work->stretch_y += work->grow;
    work->grow *= 0.75f + rand_lfsr_unit() * 0.2f;
    task->pos.x += work->x;
    task->pos.y += work->y;
    task->pos.z += work->z;
    work->x *= 1.0f - (rand() & 0x7FFF) * (0.08f / 32767.0f);
    work->z *= 1.0f - rand_lcg_unit() * 0.08f;
    work->y *= 0.97f;
    work->y += rand_lfsr_unit() * 0.0321f;
}

/* Throws up to eight sparks from `from`. */
void gun_smoke_burst_create(GunnerTask *from, GunnerWork *hearth)
{
    GunnerTask *task;
    Spark *spark;
    int i, ta2, ta3;
    FormatTexture *texture = &g_effect_smoke_texture;

    ta2 = texture_get_size_code(texture->width) << 3 | texture_get_size_code(texture->height) | 0x0c91a0c0;
    ta3 = texture->address >> 3 & 0x1fffff | 0x2b200000;
    for (i = 0; i < 8; i++) {
        task = (GunnerTask *)task_create(2, 1, gun_smoke_update, k_task_name_gun_smoke);
        if (task) {
            spark = (Spark *)(task + 1);
            task->pos.x = from->pos.x + (rand_lfsr_unit() - 0.5f) * 1.0f;
            task->pos.y = from->pos.y + (rand_lfsr_unit() - 0.0f) * 1.0f;
            task->pos.z = from->pos.z + RANDOM(-0.5f, 1.0f) * 1.0f;
            task->w = 1.0f;
            spark->width = spark->height = 1229.9999f;
            spark->stretch_x = 0.1f;
            spark->stretch_y = 0.1f;
            spark->depth_scale = 1.5f;
            spark->kind = 2;
            spark->turn = rand() & 3;
            spark->wide_uvs = 1;
            spark->ta = &spark->ta0;
            spark->look = g_smoke_images_a;
            spark->time = 15.99f;
            spark->rate = CHANCE(0.25f, 0.15f);
            spark->grow = RANDOM(0.05f, 0.2f);
            spark->x = (rand_lcg_unit() - 0.5f) * 0.7f;
            spark->y = RANDOM(-0.7f, 1.0f) * 0.3f;
            spark->z = (rand_lfsr_unit() - 0.5f) * 0.7f;
            spark->ta0 = 0xa0800009;
            spark->ta1 = 0x8a400000;
            spark->ta2 = ta2;
            spark->ta3 = ta3;
            *(int *)&spark->blue = 0xff334455;
            spark->offset_color = 0;
        } else {
            i = 8;
        }
    }
}

/* A hearth: flares up from time to time, and the light it gives dies down. */
void gunner_update(void)
{
    Vec4 v;
    GunnerTask *task = ((GunnerTask *)g_task_current);
    GunnerWork *work = g_task_current_work;
    GunnerTask *top = work->owner;
    BoatWork *owner = (BoatWork *)(top + 1);
    float power, swing, time;

    ld_ext((float (*)[4])owner->matrix);
    if (!g_task_paused) {
        if (work->power > 0.0f) {
            power = work->power;
            power -= CHANCE(0.8f, 0.3f) * 0.036363636f;
            if (power < 0.0f) power = 0.0f;
            work->power = power;
            owner->glow = power;
            v.x = math_sin_turns(power * 2.5f) * power * 0.043f;
            swing = math_sin_turns(power) * power * 0.12f;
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
        time -= RANDOM(0.8f, 0.4f);
        if (time < 0.0f) {
            work->heat += CHANCE(0.0f, 50.0f);
            if (work->heat > 123.0f) {
                power = work->heat * 1.5f;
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

/* A torch: lights a new flame from time to time. */
void archer_update(void)
{
    GunnerTask *task = ((GunnerTask *)g_task_current);
    GunnerWork *work = g_task_current_work;
    GunnerTask *top = work->owner;
    BoatWork *owner = (BoatWork *)(top + 1);
    float time, wait;

    ld_ext((float (*)[4])owner->matrix);
    if (!g_task_paused) {
        ftrv((float *)work->place, (float *)&task->pos);
        task->w = 1.0f;
        time = work->time;
        time -= RANDOM(0.8f, 0.4f);
        if (time < 0.0f) {
            work->heat += CHANCE(0.0f, 50.0f);
            if (work->heat > 203.0f) {
                wait = work->heat * RANDOM(1.5f, 3.0f);
                work->heat = 0.0f;
            } else {
                wait = work->heat;
                if (!(rand() & 7)) wait *= 0.25f;
            }
            time = work->rest + wait * 0.3f;
            archer_fire_arrow(task, work);
        }
        work->time = time;
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

/* Starts a hearth at `place`, on task `index` of `owners`. */
void gunner_create(Vec4 *place, void *images, void *owners, int index, float rest, void *spread, char *look)
{
    GunnerTask *owner = ((BoatOwners *)owners)->task[index];
    GunnerTask *task = (GunnerTask *)task_create(8, 1, gunner_update, k_task_name_gunner);
    GunnerWork *work = (GunnerWork *)(task + 1);

    work->place = place;
    work->spread = *(FireSpread *)spread;
    work->owner = owner;
    work->rest = rest;
    work->time = (rand() & 0x7FFF) * rest * (1.0f / 32767.0f);
    *(Image *)&work->image = ((Image *)images)[1];
    work->image->format |= 0x9491a0c0;
    *(Image *)&work->image3 = ((Image *)images)[4];
    work->image3->format |= 0x8491a0c0;
    work->look = look;
    if (0) work->owner = owner; /* SHC regalloc barrier */
}

/* === 8c086000 === */





typedef struct {
    void *owner;
    int unk_004[4];
    Shape shape;                    /* 0x14 */
    int boat;
    float rest, time;
    int unk_038[2];
    int look, look2;
    Image surface[3];             /* 0x48 */
    int life;
} ArcherWork;


extern char k_task_name_archer[];

/* Makes one of the effects run by 8c085da0, with three pictures. */
void archer_create(void *owner, register void *surfaces, void *table, register int index, float scale, void *shape,
                  int look, int look2)
{
    register Task *task;
    register ArcherWork *work;

    index = (int)((Owners *)table)->entry[index];
    task = task_create(8, 1, archer_update, k_task_name_archer);
    work = (ArcherWork *)(task + 1);

    work->owner = owner;
    work->shape = *(Shape *)shape;
    work->boat = index;
    work->rest = scale;
    work->time = (rand() & 0x7FFF) * scale * 3.051851e-5f;
    work->surface[0] = ((Image *)surfaces)[2];
    work->surface[0].texture->format |= 0x94B1A0C0;
    work->surface[1] = ((Image *)surfaces)[4];
    work->surface[1].texture->format |= 0x8491A0C0;
    work->surface[2] = ((Image *)surfaces)[3];
    work->surface[2].texture->format |= 0x8491A0C0;
    work->look = look;
    work->look2 = look2;
    work->life = (1.0f - stage_get_effect_load() * 0.3f) * 15.0f;
}