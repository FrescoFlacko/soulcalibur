/* @unit 8c06c0e0-8c06cd40 @fill NOP:00 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;
    int unk_30, unk_34, unk_38, unk_3C;
} Task;

typedef struct {
    int first;
    unsigned second;
} Skin;

typedef struct {
    int unk_00;
    Skin skin1;                     /* 0x04 */
    Skin skin2;                     /* 0x0C */
    int least;                     /* 0x14 */
    int spread;                     /* 0x18 */
    int timer;                      /* 0x1C */
    int fail_cnt;                   /* 0x20 */
    int mode;                       /* 0x24 */
    int unk_28;                     /* 0x28 */
    float prob;                     /* 0x2C */
    float height;                   /* 0x30 */
    float z_min[2];                 /* 0x34 */
    float z_max[2];                 /* 0x3C */
    void *points;                   /* 0x44 */
    unsigned ta0, ta1, ta2, ta3;    /* 0x48..0x54 */
    union {
        unsigned col;
        unsigned char col_b[4];
    } ucol;                         /* 0x58 */
    unsigned pad0;                  /* 0x5C */
    int unk_60[2];                  /* 0x60..0x64 */
    unsigned ta2_0, ta2_1, ta2_2, ta2_3; /* 0x68..0x74 */
    int unk_78[7];                  /* 0x78..0x90 */
    Task *sub0;                     /* 0x94 */
    Task *sub1;                     /* 0x98 */
    Task *sub2;                     /* 0x9C */
    float fade;                     /* 0xA0 */
} RainCre;

typedef struct {
    float x, y, z, w;
} RainPoint;

typedef struct {
    int unk_00;                     /* 0x00 */
    int unk_04[3];                  /* 0x04..0x0C */
    RainPoint p[3];                    /* 0x10..0x3C */
    int unk_40[15];                 /* 0x40..0x78 */
    float vx, vy, vz;               /* 0x7C..0x84 */
} RainWork;

typedef struct {
    float m[3][4];
    float tx, ty, tz, tw;
} Joint;

typedef struct {
    char pad[0x1d4];
    Joint *skel;
    char pad2[0x45dc - 0x1d8];
} FighterModel;

typedef struct {
    char pad[0xfc];
    float rx, ry, rz;               /* 0xFC..0x104 */
    char pad2[0x34];
    float tx, ty, tz;               /* 0x13C..0x144 */
} Camera;

typedef struct {
    float x, y, z;
} Wind;

typedef struct {
    Task hdr;
    void *work;
} RippleGroupTask;

typedef struct {
    char pad[0xbc];
    unsigned tsp;
    unsigned tex;
} SplashGroupTask;

typedef struct {
    int unk_00[3];
    int w, h;                       /* 0x0C, 0x10 */
    int unk_14[2];
    unsigned addr;                  /* 0x1C */
} Surface;

typedef struct {
    char pad[0x17afe0];
    char table[1];
} WorkRam;

typedef struct {
    unsigned cmd, isp, tsp, tex;
    unsigned pad[4];
} ListHeader;

typedef struct {
    char unk_00[46];
    short a;
    char unk_30[36];
    short b;
} PaletteMesh;

typedef struct {
    int unk_00[4];
    PaletteMesh *src0, *dst0, *src1, *dst1;
    PaletteMesh *dst2;
    float time;
} DimWork;

typedef struct {
    int unk_000;
    int unk_004;
    float unk_008;
    float unk_00C;
    short *source2;
    short *target2;
    short *source;
    short *target;
    short *target3;
    float scale;
} Flash;

typedef short Row[11];
typedef struct { Row row[8]; } Palettes;
typedef struct {
    int unk_000[112];
    Palettes *colours;              /* 0x1C0 */
    short palette[8][44];           /* 0x1C4 */
} Game;

typedef struct {
    char pad_0000[0x5C30];
    int character;
    char pad_5C34[0x164];
    int active;
    char pad_5D9C[0x86DC - 0x5D9C];
} Fighter;

typedef struct {
    char unk_00[12];
    float sx, sy;
} SpriteScale;

typedef struct {
    SpriteScale *sprite;
    float phase;
    float sx, sy;
} WScntl;

extern Task *g_task_current;
extern void *g_task_current_work;
extern ListHeader *g_task_sq_ptr;
extern int g_system_paused;
extern int g_task_paused;
extern unsigned g_task_active_count;
extern unsigned g_task_capacity;
extern int g_task_prewarming;
extern int g_system_demo_kind;
extern FighterModel g_fighter_models[2];
extern Camera g_camera_state;
extern Wind g_wind_vector;
extern void *g_view_matrix;
extern void *g_vec4_origin;
extern WorkRam *g_work_ram;
extern Surface g_effect_glow_texture;
extern Game g_match;
extern int g_match_rule;
extern Fighter g_fighters[2];
extern float g_character_effect_load[];
extern int g_stage_rain_harbor_objects;

extern char k_task_name_rain_drop[];
extern char k_task_name_rain_spawner[];
extern char k_task_name_rain_ripple_group[];
extern char k_task_name_rain_splash_group[];
extern char k_task_name_rain_body_splash_group[];
extern char k_task_name_stage_light_dim[];
extern char k_task_name_water_scale_pulse[];

extern Task *task_create(int group, int priority, void (*update)(void), char *name);
extern void rain_drop_update(void);
extern void rain_body_splash_group_draw(void);
extern void rain_splash_group_noop(void);
extern void rain_ripple_group_draw(void);
extern void water_scale_pulse(void);
extern int syTmrGenGetCount(void);
extern int rand(void);
extern float rand_lfsr_unit(void);
extern float math_sin_turns(float);
extern float math_get_last_cos(void);
extern void math_mtx_rot_zyx(float *m, float x, float y, float z);
extern int ring_is_outside(float x, float z);
extern int rand_lfsr(void);
extern void math_load_matrix_and_translate(void *, void *);
extern int texture_create_uv_grid(void *out, int base, int count, int a, int b, int c, int d, int e, int w, int h, int i, int j, int k);
extern int archive_get_entry(int file, int index);
extern void texture_load_pal4(int file, int first, int kind, Skin *out, char *table);
extern int texture_get_size_code(int size);
extern void task_run_all(void);
extern void texture_free_stage_pages(void);
extern void wind_init_storm(void);
extern int task_pool_init(int base, int count);
extern int stage_objects_create(int base, void *d);
extern SpriteScale *water_create(int, int, int, float, float, float, float, float, float, int, int);

void rain_spawner_update(void)
{
    Task *self = g_task_current;
    RainCre *w = (RainCre *)g_task_current_work;
    int paused = g_system_paused | g_task_paused;
    int i, timer;

    for (i = 0; i < 2; i++) {
        Joint *skel = g_fighter_models[i].skel;
        float lo, hi;
        if ((hi = skel[4].ty + 0.4f) > (lo = skel[16].ty)) {
            if (lo > skel[19].ty) lo = skel[19].ty;
            lo -= 0.15f;
        } else {
            float tmp = lo;
            lo = hi;
            hi = tmp;
            if (skel[19].ty > hi) hi = skel[19].ty;
            hi = hi + 0.15f;
        }
        w->z_min[i] = lo;
        w->z_max[i] = hi;
    }

    if (0) { w->unk_00 = w->unk_00; } /* SHC regalloc barrier */
    for (;;) { break; }
    timer = w->timer;
    if (!paused) {
        float fade = w->fade;
        fade -= g_system_demo_kind == 0 ? 0.00041666667f : 0.00083333334f;
        if (fade < 0.0f) fade = 0.0f;
        w->fade = fade;
        w->timer = timer - 1;
        if (g_task_capacity - g_task_active_count > 10 && (timer <= 0 || w->mode != 0)) {
            Task *t = task_create(7, 1, rain_drop_update, k_task_name_rain_drop);
            if (t != 0) {
                RainWork *rw = (RainWork *)(t + 1);
                w->timer = (syTmrGenGetCount() & w->spread) + w->least;
                if (w->least != 0) {
                    w->timer += self->children / 8;
                }
                w->fail_cnt = 0;
                if (w->mode == 0) {
                    RainPoint pos;
                    Joint m;
                    Camera *cam = &g_camera_state;
                    float u = rand_lfsr_unit();
                    if (0) { w->height = 0.4f; w->height = 9.5f; } /* SHC regalloc barrier */
                    if (u > w->prob) {
                        int tries = 2;
                        float r, ang, s, c;
                        do {
                            r = rand_lfsr_unit() * 9.5f;
                        } while (r > 5.0f && --tries > 0);
                        ang = rand_lfsr_unit() * 0.22222223f;
                        ang -= 0.111111115f;
                        s = math_sin_turns(ang);
                        c = math_get_last_cos();
                        pos.x = r * s;
                        pos.z = -(r * c);
                        if (fabsf(ang) < 0.077777777f) {
                            float y = rand_lfsr_unit() * 2.0f;
                            pos.y = 0.47f * r + y;
                        } else {
                            pos.y = rand_lfsr_unit() * 7.0f + 1.0f;
                        }
                        if (0) { w->height = r; w->height = r; } /* SHC regalloc barrier */
                    } else {
                        float r = rand_lfsr_unit();
                        float ang = rand_lfsr_unit();
                        float s, c;
                        r *= 9.5f;
                        ang *= 0.7777778f;
                        ang -= 0.3888889f;
                        ang += 0.5f;
                        s = math_sin_turns(ang);
                        c = math_get_last_cos();
                        pos.x = r * s;
                        pos.z = -(r * c);
                        pos.y = rand_lfsr_unit() * 8.0f + 1.0f;
                    }
                    pos.w = 1.0f;
                    math_mtx_rot_zyx((float *)&m, cam->rx, cam->ry, cam->rz);
                    m.tx = cam->tx;
                    m.ty = cam->ty;
                    m.tz = cam->tz;
                    ld_ext((float (*)[4])&m);
                    ftrv((float *)&pos, &t->x);
                    if (rand_lfsr_unit() < 0.4f) {
                        t->y = ring_is_outside(t->x, t->z) ? 0.1f : -0.84f;
                    }
                } else {
                    int tries = 3;
                    do {
                        t->x = (float)rand() * 0.000732421875f + -12.0f;
                        t->z = (float)rand() * 0.000732421875f + -12.0f;
                    } while (fabsf(t->x) > 10.0f || (fabsf(t->z) > 10.0f && tries-- > 0));
                    /* SHC regalloc barrier */
                    if (0) { w->height = 0.000732421875f; w->height = 0.000732421875f; w->height = 0.000732421875f; w->height = 10.0f; w->height = 10.0f; w->height = -12.0f; }
                    t->y = (float)rand() * 0.000244140625f + 1.0f;
                    t->w = 1.0f;
                }
                rw->p[0].x = rw->p[1].x = rw->p[2].x = t->x;
                rw->p[0].y = rw->p[1].y = rw->p[2].y = t->y;
                rw->p[0].z = rw->p[1].z = rw->p[2].z = t->z;
                {
                    Wind *wind = &g_wind_vector;
                    rw->vx = wind->x * 0.0625f;
                    rw->vy = (float)(rand() & 0x7fff) * 9.765923e-6f + 0.25839997f;
                    rw->vz = -(wind->z * 0.0625f);
                }
                rw->unk_00 = 2;
                if (0) { w->unk_00 = rw->unk_00; } /* SHC regalloc barrier */
            } else {
                for (;;) { break; }
                w->timer = (rand_lfsr() & 7) + 1;
                w->fail_cnt++;
            }
        }
    }

    w->height = 13.0f - (float)w->fail_cnt * 0.5f;
    w->ucol.col_b[3] = 0xaa;
    math_load_matrix_and_translate(&g_view_matrix, &g_vec4_origin);
    if (g_task_prewarming == 0) {
        ListHeader *h = g_task_sq_ptr;
        h->cmd = 0x80880002;
        h->isp = 0x88800000;
        h->tsp = 0x849000c0;
        h->tex = 0;
        prefetch(h);
        g_task_sq_ptr = h + 1;
    }
}

int rain_create(int base, int file)
{
    int n = g_system_demo_kind < 0 ? 9 : 3;
    int i;
    void *saved_pts;
    Skin *saved_s1, *saved_s2;

    for (i = 0; i < n; i++) {
        Task *t = task_create(7, 1, rain_spawner_update, k_task_name_rain_spawner);
        RainCre *w = (RainCre *)(t + 1);
        Task *sub;

        w->unk_00 = 2;
        if (i == 0) {
            base = texture_create_uv_grid(&w->points, base, 9, 16, 16, 0, 0, 4, 64, 64, 0, 0, 0);
            saved_pts = w->points;
            texture_load_pal4(archive_get_entry(file, 1), 1, 17, &w->skin1, g_work_ram->table);
            texture_load_pal4(archive_get_entry(file, 2), 1, 16, &w->skin2, g_work_ram->table);
            saved_s1 = &w->skin1;
            saved_s2 = &w->skin2;
        } else {
            w->points = saved_pts;
            w->skin1 = *saved_s1;
            w->skin2 = *saved_s2;
        }
        w->ta0 = 0xa0800009;
        w->ta1 = 0x8a400000;
        w->ta2 = 0x8491a0db;
        w->ta3 = w->skin1.second;
        w->ucol.col = 0xffffffff;
        w->pad0 = 0;
        w->ta2_0 = 0x80880009;
        w->ta2_1 = 0xca400000;
        w->ta2_2 = 0x0c91a0c9;
        w->ta2_3 = w->skin2.second;
        w->least = 0;
        w->spread = 1;
        w->unk_28 = 180;
        w->prob = 0.55f;
        w->fade = 1.0f;
        g_task_current = t;
        sub = task_create(8, 1, rain_ripple_group_draw, k_task_name_rain_ripple_group);
        w->sub0 = sub, *(void **)(sub + 1) = &((RippleGroupTask *)g_task_current)->work;
        sub = task_create(7, 1, rain_splash_group_noop, k_task_name_rain_splash_group);
        w->sub1 = sub;
        *(int *)(sub + 1) = 2;
        sub = task_create(7, 1, rain_body_splash_group_draw, k_task_name_rain_body_splash_group);
        w->sub2 = sub;
        *(int *)(sub + 1) = 2;
        {
            Surface *s = &g_effect_glow_texture;
            ((SplashGroupTask *)sub)->tsp = (texture_get_size_code(s->w) << 3) | texture_get_size_code(s->h) | 0x8491a0c0;
            ((SplashGroupTask *)sub)->tex = ((s->addr >> 3) & 0x1fffff) | 0x2ec00000;
        }
        g_task_current = 0;
    }
    return base;
}

void stage_light_dim_update(void)
{
    DimWork *w = (DimWork *)g_task_current_work;
    float a = w->time;
    PaletteMesh *src, *dst;
    a -= g_system_demo_kind == 0 ? 0.00041666667f : 0.00083333334f;
    if (a < 0.0f) a = 0.0f;
    w->time = a;
    src = w->src1;
    dst = w->dst1;
    math_sin_turns(a);
    dst->a = src->a * a;
    src = w->src0;
    dst = w->dst0;
    dst->b = src->b * (0.4f * a + 0.6f);
    dst = w->dst2;
    dst->b = src->b * a;
}

void *stage_light_dim_create(void *caller)
{
    register Task *task = task_create(0, 1, stage_light_dim_update, k_task_name_stage_light_dim);
    register Flash *work = (Flash *)(task + 1);
    register Game *game = &g_match;
    Palettes *colours = game->colours;

    work->unk_000 = 0;
    work->unk_004 = 0;
    work->source2 = colours->row[5];
    work->target2 = game->palette[1];
    work->source = colours->row[1];
    work->target = game->palette[0];
    work->target3 = game->palette[2];
    work->scale = 1.0f;
    return caller;
}

void stage_rain_harbor_update(void)
{
    int i;

    task_run_all();
    for (i = 15 & syTmrGenGetCount(); i > 0; i--) {
        rand_lfsr();
        rand();
    }
}

float stage_get_effect_load(void)
{
    int special = 0;
    float total = 0.0f;

    if (g_match_rule == 13) {
        total = -0.3f;
        special = 1;
    } else {
        Fighter *p = g_fighters, *q = g_fighters;
        Fighter *end = &g_fighters[2];
        int stride = sizeof(Fighter);
        for (; p < end; p = (Fighter *)((char *)p + stride), q = (Fighter *)((char *)q + stride)) {
            int ch = p->character;
            if (ch >= 1 && ch <= 20 && q->active != 0) {
                total += g_character_effect_load[ch];
            }
        }
        if (0) { if (p < end) p = end; } /* SHC regalloc barrier */
    }
    if (0) special = 1; /* SHC regalloc barrier */
    if (total < 1.0f && !special && (g_match_rule == 7 || g_match_rule == 8)) {
        total = 0.765f;
    }
    if (g_system_demo_kind != 0 && total > 0.0f) {
        total *= 0.765f;
    }
    return total;
}

int stage_rain_harbor_setup(int base, int file)
{
    int p;
    float s, c;
    SpriteScale *ws;
    Task *t;
    WScntl *w;

    texture_free_stage_pages();
    wind_init_storm();
    p = (int)(g_system_demo_kind < 0 ? 400.0f : (1.0f - stage_get_effect_load() * 0.2f) * 160.0f);
    p = stage_objects_create(task_pool_init(base, p), &g_stage_rain_harbor_objects);
    s = math_sin_turns(0.4f);
    c = math_get_last_cos();
    s *= 0.0023f;
    c *= 0.0023f;
    ws = water_create(archive_get_entry(file, 0), 70, 64, s, c, 0.5f, 0.24f, 0.02f, -0.64f, 0x20000000, 0);
    t = task_create(0, 1, water_scale_pulse, k_task_name_water_scale_pulse);
    w = (WScntl *)(t + 1);
    w->sprite = ws;
    w->sx = ws->sx;
    w->sy = ws->sy;
    w->phase = rand_lfsr_unit();
    if (0) { *(int *)&p = 0; } /* SHC regalloc barrier */
    return rain_create((int)stage_light_dim_create((void *)p), file);
}
