/* @unit 8c0733a0-8c074d20 @fill NOP:00 -round=zero -speed */
#include "game/sh4_math.h"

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
typedef struct { short v[44]; } Half;
typedef struct { short head[11]; Half half[2]; } Pose;
typedef struct { char unk_000[0x1c0]; Pose *pose; Half half[2]; char unk_274[0x2cc - 0x274]; float wind_x, wind_y, wind_z; } MatchState;
typedef struct { int step, count; char unk_08[12]; Half *from0, *to0, *from1, *to1; } Pair;
typedef struct { char unk_00[28]; unsigned address; char unk_20[16]; unsigned param; char unk_34[12]; } Texture;
typedef struct {
    int unk_00, unk_04, tsp; unsigned texture; float u, v; int unk_18;
    float m[12]; float x, y, z;
} Sheet;
typedef struct {
    Texture *frames; Sheet *sheet; int count; float du, dv, time, step; int unk_1C;
    float base_y, unk_24, size, phase, rate, range;
    Vec3 rot; int kind, tsp;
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
typedef struct { unsigned v[8]; } Header;
typedef struct {
    unsigned parameter;
    unsigned isp;
    unsigned tsp;
    unsigned texture;
    unsigned color;
    unsigned offset;
} ColorPacket;

typedef struct { Header head; Vec4 at; int unk_30; int most; } Fire;
typedef struct { ColorPacket head; int pad[2]; Vec4 at; int unk_30; int most; } FireInit;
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
typedef struct { Texture *texture; unsigned mode; } Skin;
typedef struct { unsigned parameter, isp, tsp, texture; } Packet;
typedef struct { int v[4]; } Corner;
typedef struct {
    float nx, ny, nz;
    short ta_list; unsigned char rotation_mode, fade_ease, point_count, own_uvs, own_points, shadow_alpha;
    Packet *packet;
    union { unsigned all; unsigned char part[4]; } color;
    int offset_color;
    char unk_20[16];
    Corner corner[4];
    char unk_70[8];
    Packet own;
    char unk_88[16];
    Skin *skins;
    float time, glow;
} Shine;
typedef struct { char unk_00[56]; Vec3 eye; char unk_44[16]; Vec3 look; } Camera;
typedef struct { char unk_00[0x17afe0]; char table[32]; } StageMem;

/* --- 0x8c073d60..0x8c074d20 --- */
typedef struct {
    char unk_00[0x44];
    int end_mem;        /* 0x44 */
    Skin skin0;         /* 0x48 */
    Skin skin1;         /* 0x50 */
    Skin skin2;         /* 0x58 */
    void *tex0;         /* 0x60 */
    void *tex1;         /* 0x64 */
} BossWork;

typedef struct {
    char unk_00[32];
    float u, v, sx, sy, sz;         /* 0x20..0x30 */
    unsigned char ta_list;           /* 0x34 */
    unsigned char reload_view;           /* 0x35 */
    unsigned char on_ground;           /* 0x36 */
    unsigned char odd;              /* 0x37 */
    unsigned char wide_uvs;           /* 0x38 */
    unsigned char fade_ease;           /* 0x39 */
    unsigned short frame;           /* 0x3A */
    ColorPacket *packet;                /* 0x3C */
    void *frames;                   /* 0x40 */
    ColorPacket own;                    /* 0x44..0x58 */
    char unk_5C[8];                 /* 0x5C..0x63 */
    Vec4 at;                        /* 0x64..0x73 */
    unsigned color0;                /* 0x74 */
    float time, rate;               /* 0x78, 0x7C */
    char unk_80[12];                /* 0x80..0x8B */
    float flicker, depth;           /* 0x8C, 0x90 */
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
typedef struct { short n; } CountBox;
extern CountBox g_stage_position_count;
extern char k_task_name_fire_cavern_light_blur[], k_task_name_fire_spark[], k_task_name_water_shine[];
extern char k_task_name_fire_cavern_boss[], k_task_name_stage_lamp_flame[], k_task_name_stage_flame_flicker[], k_task_name_fire_cavern_flame2[];
extern char k_task_name_fire_cavern_flame3[], k_task_name_fire_cavern_flame4[], k_task_name_fire_spark_emitter[], k_task_name_stage_lamp_glow[], k_task_name_fire_cavern_palette_blink[];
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
extern int texture_create_uv_grid(void **, int, int, int, int, int, int, int, int, int, int, int, int);
extern int ring_is_outside(float, float);
extern int stage_objects_create(int, void *);
extern void water_create(int, int, int, float, float, float, float, float, float, int, void (*)(void));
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
    Task *t = task_create(0, 1, stage_fire_cavern_light_blur_update, k_task_name_fire_cavern_light_blur);
    Pair *p = (Pair *)(t + 1);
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
    if (c > 2.0f) c -= 1.0f;
    else if (c < 0.0f) c += 2.0f;
    s->u = c;
    c = s->v;
    c += f->dv;
    if (c > 2.0f) c -= 1.0f;
    else if (c < 0.0f) c += 2.0f;
    s->v = c;
    frame = &f->frames[n];
    s->texture = (frame->address >> 3 & 0x1fffff) | 0xab000000;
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

/* Darkens the strip at the bottom in a slow wave. */
void stage_fire_cavern_palette_blink(void)
{
    float *phase = (float *)g_task_current_work;
    float a, shade;
    a = *phase;
    a += (rand() & 0x7fff) * 2.4414806e-6f + 0.0f;
    a -= math_floor(a);
    *phase = a;
    shade = math_sin_turns(a) + 1.0f;
    shade *= -0.57f;
    shade += 0.23f;
    palette_shift_from_color(392, 8, shade, 7);
    g_palette_dirty_banks |= 0x1000;
}

/* A spark in the wind: it lights up, burns and fades. */
void fire_spark_update(void)
{
    Task *t = g_task_current;
    Spark *p = (Spark *)g_task_current_work;
    register MatchState *world;
    float left = p->left;
    float speed;
    float dx;
    float dz;

    left -= (rand() & 0x7fff) * 0.000018311105f + 0.6f;
    if (0.0f > left) {
        task_destroy(t, 0);
        return;
    }
    p->left = left;
    dz = left * p->scale;
    if (dz > 0.4f) {
        dz += -0.4f;
        dz = 1.0f - (dz * 2.5f);
        speed = 1.0f - dz * dz;
        dz = math_sin_turns(speed * 0.25f);
        p->alpha = p->alpha2 * dz;
        if (!(rand() & 7)) {
            p->green++;
            p->blue += 1;
            p->green2++;
            p->blue2 += 1;
        }
    } else {
        if (dz < 0.125f) {
            dz *= 7.6999994f;
        } else {
            speed = 0.4f - dz; dz = speed * 3.5f;
        }
        p->alpha = 255;
        p->red = (dz * 75.0f);
        p->green = dz * 80.0f;
        p->blue = dz * 98.0f;
        p->flags = 0xc000000 | p->flags & 0x3ffffff;
        p->dy *= 0.93f;
    }
    p->drift_x += (rand() & 0x7fff) * 6.1037014e-7f;
    p->drift_z += (0x7fff & rand()) * 6.1037014e-7f;
    speed = p->speed;
    speed *= 0.99f;
    p->speed = speed;
    speed += speed * math_sin_turns(math_fract(left * 100.0f));
    world = &g_match;
    dx = world->wind_x * p->drift_x;
    dz = world->wind_z * p->drift_z;
    t->x += (p->dx + dx) * speed;
    t->z += (p->dz + dz) * speed;
    t->y += p->dy + 0.01f * world->wind_y;
    if (p->dy < 0.04f) {
        p->dy += (rand() & 0x7fff) * 1.0071108e-7f - rand_lfsr_unit() * 0.0005f;
    }
}

/* A fire: throws out sparks as long as it has fewer than it may. */
void fire_spark_emitter_update(void)
{
    Task *t = g_task_current, *n;
    Fire *f = (Fire *)g_task_current_work;
    SparkInit *s;
    if (!g_task_paused && t->children < f->most) {
        n = task_create(2, 1, fire_spark_update, k_task_name_fire_spark);
        if (n) {
            s = (SparkInit *)(n + 1);
            s->way.x = rand_lfsr_unit() * 0.6f - 0.3f;
            s->way.z = rand_lfsr_unit() * 0.6f - 0.3f;
            n->x = f->at.x + s->way.x;
            n->z = f->at.z + s->way.z;
            n->w = 1.0f;
            n->y = f->at.y + rand_lfsr_unit() * 0.1f;
            math_vec3_normalize(&s->way);
            s->own = f->head;
            s->own.v[4] = s->color0 = 0xaa4c300f;
            s->speed = 0.01f;
            s->u = s->v = 491.99995f;
            s->sx = s->sy = 0.45f;
            s->sz = 1.0f;
            s->ta_list = 2;
            s->flip = rand() & 3;
            s->fade_ease = 1;
            s->packet = &s->own;
            s->texture = g_effect_full_uvs;
            s->life = (float)(rand() & 0x7fff) * 0.0020447402f + rand_lfsr_unit() * 67.0f + 2.0f;
            s->fade = 1.0f / s->life;
        }
    }
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

/* Keeps the shine under the camera, facing it, and plays its 16 textures backwards. */
void water_shine_update(void)
{
    Task *t = g_task_current;
    Shine *s = (Shine *)g_task_current_work;
    Task *parent = t->parent;
    Camera *c = *(Camera **)(parent + 1);
    float a;
    int n;
    t->x = c->eye.x;
    t->y = -c->eye.y + 1.0f;
    t->z = c->eye.z;
    s->nx = -c->look.x;
    s->nz = -c->look.z;
    s->ny = c->look.y;
    a = s->time;
    a += rand_lfsr_unit() * 0.1f + 0.25f;
    n = (int)a;
    if (n >= 16) {
        a -= 16.0f;
        n = 0;
    }
    s->time = a;
    s->own.texture = s->skins[15 - n].mode;
    a = s->glow;
    a -= rand_lfsr_unit() * 0.03f;
    a -= math_floor(a);
    s->glow = a;
    s->color.part[3] = (int)(math_cos_turns(a) * 55.0f + 200.0f);
}

/* Starts the shine on the water, with its 16 textures at `base`; returns the end of them. */
Skin *water_shine_create(int file, unsigned base)
{
    Task *t = task_create(4, 1, water_shine_update, k_task_name_water_shine);
    Shine *s = (Shine *)(t + 1);
    Skin *skin = (Skin *)((base + 31) & ~31), *end;
    int i;
    end = skin + 16;
    s->skins = skin;
    s->nx = 0.0f;
    s->ny = 0.0f;
    s->nz = 0.0f;
    t->w = 1.0f;
    s->ta_list = 2;
    s->rotation_mode = 1;
    s->point_count = 4;
    s->own_points = 0;
    s->packet = &s->own;
    s->color.all = 0xddffffff;
    s->offset_color = 0x201000;
    for (i = 0; i < 4; i++) s->corner[i] = g_water_shine_corners[i];
    file = archive_get_entry(file, 4);
    for (i = 0; i < 16; i++) {
        texture_load_pal4(archive_get_entry(file, i), 1, 19, skin, g_work_ram->table);
        skin++;
    }
    s->own.parameter = 0x80880009;
    s->own.isp = 0xca400000;
    s->own.tsp = s->skins->texture->param | 0x9491a0c0;
    return end;
}

int stage_fire_cavern_setup(int base, int file)
{
    Task *t;
    BossWork *boss;
    void *tex0, *tex1, *tex2;
    Vec4 *p, *p_save, *p_plus5;
    int idx, n, n_save;
    float x, y, z;
    float s, c;
    int sub;
    float *pf;
    volatile int *vp;
    int v0;

    /* SHC regalloc barrier */
    if (0) { int v1,v2,v3,v4,v5,v6,v7,v8,v9,v10,v11,v12,v13,v14,v15,v16,v17,v18,v19,v20,v21,v22,v23,v24,v25,v26,v27,v28,v29,v30,v31,v32,v33,v34,v35,v36,v37,v38,v39,v40,v41,v42,v43,v44,v45,v46,v47,v48,v49,v50,v51,v52,v53,v54,v55,v56,v57,v58,v59,v60,v61,v62,v63,v64,v65,v66,v67,v68,v69,v70,v71,v72,v73,v74,v75,v76,v77,v78,v79,v80,v81,v82,v83,v84,v85,v86,v87,v88,v89,v90,v91,v92,v93,v94,v95,v96,v97,v98,v99,v100; *vp = v0; *vp = v1; *vp = v2; *vp = v3; *vp = v4; *vp = v5; *vp = v6; *vp = v7; *vp = v8; *vp = v9; *vp = v10; *vp = v11; *vp = v12; *vp = v13; *vp = v14; *vp = v15; *vp = v16; *vp = v17; *vp = v18; *vp = v19; *vp = v20; *vp = v21; *vp = v22; *vp = v23; *vp = v24; *vp = v25; *vp = v26; *vp = v27; *vp = v28; *vp = v29; *vp = v30; *vp = v31; *vp = v32; *vp = v33; *vp = v34; *vp = v35; *vp = v36; *vp = v37; *vp = v38; *vp = v39; *vp = v40; *vp = v41; *vp = v42; *vp = v43; *vp = v44; *vp = v45; *vp = v46; *vp = v47; *vp = v48; *vp = v49; *vp = v50; *vp = v51; *vp = v52; *vp = v53; *vp = v54; *vp = v55; *vp = v56; *vp = v57; *vp = v58; *vp = v59; *vp = v60; *vp = v61; *vp = v62; *vp = v63; *vp = v64; *vp = v65; *vp = v66; *vp = v67; *vp = v68; *vp = v69; *vp = v70; *vp = v71; *vp = v72; *vp = v73; *vp = v74; *vp = v75; *vp = v76; *vp = v77; *vp = v78; *vp = v79; *vp = v80; *vp = v81; *vp = v82; *vp = v83; *vp = v84; *vp = v85; *vp = v86; *vp = v87; *vp = v88; *vp = v89; *vp = v90; *vp = v91; *vp = v92; *vp = v93; *vp = v94; *vp = v95; *vp = v96; *vp = v97; *vp = v98; *vp = v99; *vp = v100; }
    texture_free_stage_pages();
    wind_init_rotating_strong();
    base = task_pool_init(base, 200);
    t = task_create(0, 1, stage_fire_cavern_boss_update, k_task_name_fire_cavern_boss);
    boss = (BossWork *)(t + 1);
    g_task_current = t;
    texture_load_pal4(archive_get_entry(file, 1), 1, 16, &boss->skin0, g_work_ram->table);
    texture_load_pal4(archive_get_entry(file, 2), 1, 17, &boss->skin2, g_work_ram->table);
    texture_load_pal4(archive_get_entry(file, 3), 1, 18, &boss->skin1, g_work_ram->table);
    base = stage_fire_cavern_light_blur_create(base);
    {
        Vec4 *dst = g_stage_position_list;
        int cnt = g_stage_position_count.n;
        Vec4 *src = dst;
        int i;
        for (i = 0; i < cnt; i++) {
            if (i == 11) src++;
            *dst++ = *src++;
        }
        g_stage_position_count.n--;
    }
    p = g_stage_position_list;
    base = texture_create_uv_grid(&tex0, base, 33, 40, 39, 0, 1, 6, 256, 256, 0, 0, 0);
    base = texture_create_uv_grid(&tex1, base, 16, 24, 24, 0, 0, 4, 128, 128, 0, 0, 0);
    boss->tex0 = tex0;
    boss->tex1 = tex1;

    /* S-Fire */
    x = p->x;
    y = p->y;
    z = p->z;
    while (!ring_is_outside(x, z)) {
        t = task_create(1, 1, stage_lamp_flame_on_joint_update, k_task_name_stage_lamp_flame);
        if (t) {
            LampWork *w = (LampWork *)(t + 1);
            w->at.x = x;
            w->at.y = y;
            w->at.z = z;
            w->at.w = 1.0f;
            w->u = 245.99997f;
            w->v = 0.59999995f;
            w->sx = RANDOM(0.1f) + 0.9f;
            w->sy = RANDOM(0.1f) + 0.9f;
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
            w->own.parameter = 0xa0840009;
            w->own.isp = 0xca400000;
            w->own.tsp = boss->skin0.texture->param | 0x8491a0c0;
            w->own.texture = boss->skin0.mode;
            w->own.color = w->color0 = 0xc8e8e8ff;
            w->own.offset = 0;
            w->rate = RANDOM(0.1f) + 0.45f;
            w->time = rand_lfsr_unit() * 66.0f;
            p++;
            x = p->x;
            y = p->y;
            z = p->z;
        }
    }

    idx = 0;
    n = 6;
    p_save = p;
    p_plus5 = p + 5;
    n_save = n;

    /* N-Fire */
    while (n-- > 1) {
        LampWork *w;
        t = task_create(1, 1, stage_flame33_flicker_update, k_task_name_stage_flame_flicker);
        w = (LampWork *)(t + 1);
        t->index = idx++;
        x = p->x;
        y = p->y;
        z = p->z;
        w->at.x = t->x = x;
        t->y = y;
        w->at.y = y;
        t->z = z;
        w->at.z = z;
        w->at.w = t->w = 1.0f;
        w->u = 491.99995f;
        w->v = 0.84999995f;
        w->sx = RANDOM(0.1f) + 0.9f;
        w->sy = RANDOM(0.1f) + 0.9f;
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
        w->own.parameter = 0xa0840009;
        w->own.isp = 0xca400000;
        w->own.tsp = boss->skin0.texture->param | 0x8491a0c0;
        w->own.texture = boss->skin0.mode;
        w->own.color = w->color0 = 0xc0ffe8e8;
        w->own.offset = 0;
        w->rate = RANDOM(0.1f) + 0.45f;
        w->time = rand_lfsr_unit() * 66.0f;
        w->depth = 0.05f;
        w->flicker = rand_lfsr_unit();
        p++;
    }

    /* N-Fire2 */
    p = p_save;
    n = n_save;
    while (n-- > 1) {
        LampWork *w;
        t = task_create(1, 1, stage_flame16_flicker_update, k_task_name_fire_cavern_flame2);
        w = (LampWork *)(t + 1);
        t->index = idx++;
        x = p->x;
        y = p->y;
        z = p->z;
        w->at.x = t->x = x;
        y += -0.1f;
        w->at.y = t->y = y;
        w->at.z = t->z = z;
        w->at.w = t->w = 1.0f;
        w->u = 645.74995f;
        w->v = 0.9999999f;
        w->sx = RANDOM(0.1f) + 0.9f;
        w->sy = RANDOM(0.1f) + 0.9f;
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
        w->own.parameter = 0xa0840009;
        w->own.isp = 0xca400000;
        w->own.tsp = boss->skin1.texture->param | 0x8491a0c0;
        w->own.texture = boss->skin1.mode;
        w->own.color = w->color0 = 0xa8ffb0d0;
        w->own.offset = 0;
        w->rate = RANDOM(0.1f) + 0.55f;
        w->time = rand_lfsr_unit() * 66.0f;
        w->depth = 0.125f;
        w->flicker = RANDOM(1.0f);
        p++;
    }

    /* N-Fire3 */
    if (stage_get_effect_load() < 1.0f) {
        p = p_save;
        n = n_save;
        while (n-- > 1) {
            LampWork *w;
            t = task_create(1, 1, stage_flame33_flicker_update, k_task_name_fire_cavern_flame3);
            w = (LampWork *)(t + 1);
            t->index = idx++;
            x = p->x;
            y = p->y;
            z = p->z;
            w->at.x = t->x = x;
            w->at.y = t->y = y + 0.5f;
            w->at.z = t->z = z;
            w->at.w = t->w = 1.0f;
            w->u = 953.2499f;
            w->v = -0.9999999f;
            w->sx = RANDOM(0.1f) + 0.9f;
            w->sy = RANDOM(0.1f) + 0.9f;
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
            w->own.parameter = 0xa0840009;
            w->own.isp = 0xca400000;
            w->own.tsp = boss->skin0.texture->param | 0x8491a0c0;
            w->own.texture = boss->skin0.mode;
            w->own.color = w->color0 = 0x1efff0e7;
            w->own.offset = 0;
            w->rate = RANDOM(0.05f) + 0.79f;
            w->time = rand_lfsr_unit() * 66.0f;
            w->depth = 0.125f;
            w->flicker = RANDOM(1.0f);
            p++;
        }
    }

    /* N-Fire4 */
    {
        p = p_plus5;
        n = n_save;
        while (n-- > 1) {
            LampWork *w;
            t = task_create(1, 1, stage_flame33_flicker_update, k_task_name_fire_cavern_flame4);
            w = (LampWork *)(t + 1);
            t->index = idx++;
            x = p->x;
            y = p->y;
            z = p->z;
            t->x = x;
            w->at.x = x;
            t->y = y;
            w->at.y = y;
            w->at.z = t->z = z;
            w->at.w = t->w = 1.0f;
            w->u = 553.49995f;
            w->v = -0.9999999f;
            w->sx = RANDOM(0.1f) + 0.9f;
            w->sy = RANDOM(0.1f) + 0.9f;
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
            w->own.parameter = 0xa0840009;
            w->own.isp = 0xca400000;
            w->own.tsp = boss->skin0.texture->param | 0x8491a0c0;
            w->own.texture = boss->skin0.mode;
            w->own.color = w->color0 = 0xffffffff;
            w->own.offset = 0x00282820;
            w->rate = RANDOM(0.05f) + 0.55f;
            w->time = rand_lfsr_unit() * 66.0f;
            w->depth = 0.125f;
            w->flicker = RANDOM(1.0f);
            p++;
        }
    }

    /* PertBoss */
    {
        p = p_save;
        n = n_save;
        while (n-- > 1) {
            FireInit *f;
            t = task_create(8, 1, fire_spark_emitter_update, k_task_name_fire_spark_emitter);
            f = (FireInit *)(t + 1);
            f->most = (int)((1.0f - stage_get_effect_load() * 0.2f) * 17.0f);
            f->at = *p;
            f->head.parameter = 0xa0840009;
            f->head.isp = 0xca400000;
            f->head.tsp = boss->skin2.texture->param | 0x8491a0c0;
            f->head.texture = boss->skin2.mode;
            f->head.color = 0x0fffffff;
            f->head.offset = 0;
            p++;
        }
    }

    /* S-Fire2 (1st) */
    {
        p = g_stage_position_list;
        x = p->x;
        y = p->y;
        z = p->z;
        while (!ring_is_outside(x, z)) {
            LampWork *w;
            t = task_create(1, 1, stage_lamp_glow_on_joint_update, k_task_name_stage_lamp_glow);
            w = (LampWork *)(t + 1);
            w->at.x = x;
            w->at.y = y + -0.1f;
            w->at.z = z;
            w->at.w = 1.0f;
            w->u = 430.49995f;
            w->v = 0.69999995f;
            w->sx = RANDOM(0.1f) + 0.9f;
            w->sy = RANDOM(0.1f) + 0.9f;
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
            w->own.parameter = 0xa0840009;
            w->own.isp = 0xca400000;
            w->own.tsp = boss->skin1.texture->param | 0x8491a0c0;
            w->own.texture = boss->skin1.mode;
            w->own.color = w->color0 = 0x83ffd8d8;
            w->own.offset = 0;
            w->rate = RANDOM(0.1f) + 0.3f;
            w->time = rand_lfsr_unit() * 32.0f;
            w->depth = 0.1f;
            w->flicker = rand_lfsr_unit();
            p++;
            x = p->x;
            y = p->y;
            z = p->z;
        }
    }

    /* S-Fire2 (2nd / reflection) */
    if (stage_get_effect_load() < 2.0f) {
        p = g_stage_position_list;
        base = texture_create_uv_grid(&tex2, base, 16, 24, 24, 0, 0, 4, 128, 128, 0, 0, 0);
        x = p->x;
        y = p->y;
        z = p->z;
        while (!ring_is_outside(x, z)) {
            LampWork *w;
            t = task_create(2, 1, stage_lamp_glow_on_joint_update, k_task_name_stage_lamp_glow);
            w = (LampWork *)(t + 1);
            w->at.x = x;
            w->at.y = -10.8f - y;
            w->at.z = z;
            w->at.w = 1.0f;
            w->u = 245.99997f;
            w->v = 122.99999f;
            w->sx = RANDOM(0.1f) + 0.9f;
            w->sy = RANDOM(0.1f) + 0.9f;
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
            w->own.parameter = 0xa0840009;
            w->own.isp = 0xca400000;
            w->own.tsp = boss->skin1.texture->param | 0x849180c0;
            w->own.texture = boss->skin1.mode;
            w->own.color = w->color0 = 0xffffffff;
            if (0) { *vp = 0x849180c0; } /* SHC regalloc barrier */
            w->own.offset = 0;
            w->rate = RANDOM(0.1f) + 0.35f;
            w->time = rand_lfsr_unit() * 32.0f;
            w->depth = 0.25f;
            w->flicker = rand_lfsr_unit();
            p++;
            x = p->x;
            y = p->y;
            z = p->z;
        }
    }

    base = (int)water_shine_create(file, base);
    base = stage_objects_create(base, g_stage_fire_cavern_objects);
    boss->end_mem = base;
    g_task_current = 0;
    sub = archive_get_entry(file, 0);
    math_sin_turns(0.4f);
    s = math_sin_turns(0.03f);
    c = math_get_last_cos();
    s *= 0.0013f;
    c *= 0.0013f;
    water_create(sub, 70, 16, s, c, 0.45f, 0.05f, 0.02f, -1.25f, 0x08000000, water_scrolling_sheet_update);
    palette_shift_from_color(384, 16, -0.2f, 13);
    g_task_prewarming = 1;
    task_run_all();
    g_task_prewarming = 0;
    t = task_create(0, 1, stage_fire_cavern_palette_blink, k_task_name_fire_cavern_palette_blink);
    pf = (float *)(t + 1);
    pf[0] = RANDOM(1.0f);
    pf[1] = RANDOM(1.0f);
    return boss->end_mem;
}
