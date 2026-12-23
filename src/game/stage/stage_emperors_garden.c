/* @unit 8c068680-8c069d60 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, wait;
    int state;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;
    int unk_30, unk_34, unk_38;
    unsigned int age;
} Task;

typedef struct {
    int unk_00[12];
    float x, y, z, w;
} Joint;

typedef struct {
    char unk_00[0x1d4];
    Joint *joints;
    char unk_1d8[0x45dc - 0x1d8];
} PlayerEntry;

typedef struct {
    char unk_00[0x414];
    float push_x;
    float unk_418;
    float push_z;
    char unk_420[0x5d98 - 0x420];
    int active;
    char unk_5d9c[0x86dc - 0x5d9c];
} FighterEntry;

typedef struct {
    int bone;
    float radius;
    int unk_08, unk_0C;
} HitSphere;

typedef struct { int a, b, c, d; } AreaQuad;
typedef struct {
    void *image;
    int ta2, ta3;
    int kind, most;
    int timer;                          /* 0x14 */
    int fail_cnt;                       /* 0x18 */
    int quiet;                          /* 0x1C */
    unsigned int life;                  /* 0x20 */
    float rate;                         /* 0x24 */
    float max_z;                        /* 0x28 */
    float min_y[2];                     /* 0x2C */
    float max_y[2];                     /* 0x34 */
    union {
        struct { float area_x, area_y, area_z, area_size; } f;
        AreaQuad quad;
    } q;
    void *table;                        /* 0x4C */
} Work;

typedef struct { char pad[64]; Work work; } ParentTask;

typedef struct {
    float rx, ry, rz;                   /* 0x00 */
    short ta_list;
    unsigned char rotation_mode, fade_ease;
    unsigned char point_count, unk_11, own_points, alpha2; /* 0x10 */
    int unk_14;
    unsigned char blue, unk_19, unk_1A, alpha;
    unsigned char offset_blue, offset_green, offset_red, unk_1F;
    float px, py, pz;                   /* 0x20 */
    int unk_2C;
    void *table;                        /* 0x30 */
    char unk_34[0x44];
    float vx, vy, vz;                   /* 0x78 */
    int unk_84;
    unsigned int ground_cnt;            /* 0x88 */
    unsigned int age;                   /* 0x8C */
    int unk_90;
    int flag94;                         /* 0x94 */
} Petal;

typedef struct {
    float x, y, z;
} Wind;

typedef struct {
    float m[12];
    float tx, ty, tz, tw;
} Mat4;

typedef struct {
    char unk_00[0xfc];
    float cam_x, cam_y, cam_z;          /* 0xFC */
    char unk_108[0x34];
    float pos_x, pos_y, pos_z;          /* 0x13C */
} CamData;

extern Task *g_task_current;
extern void *g_task_current_work;
extern int g_task_paused;
extern int g_task_active_count;
extern int g_task_capacity;
extern int g_system_mode;
extern int g_system_demo_kind;
extern Wind g_wind_vector;
extern PlayerEntry g_fighter_models[];
extern FighterEntry g_fighters[];
extern HitSphere g_particle_hit_spheres[];
extern CamData g_camera_state;
extern unsigned int *g_vertex_buffer_desc;
extern char k_task_name_stage_petal[];

extern int rand_lfsr(void);
extern float rand_lfsr_unit(void);
extern int math_point_in_cylinder(float *a, float *b, float r, float miny, float maxy);
extern float math_distance_3d(float *a, float *b);
extern float math_hypot_2d(float dx, float dz);
extern int ring_is_outside(float x, float z);
extern float floorf(float v);
extern void task_destroy(Task *t, int flag);
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern int syTmrGenGetCount(void);
extern int rand(void);
extern float math_sin_turns(float a);
extern float math_get_last_cos(void);
extern void math_mtx_rot_zyx(float *m, float ax, float ay, float az);
extern unsigned int syTmrGetCount(void);

void stage_petal_update(void)
{
    Task *t = g_task_current;
    Petal *p = (Petal *)g_task_current_work;
    float y;
    float vy;
    Work *w = &((ParentTask *)t->parent)->work;
    Wind *wind;
    int hit_player = 2;
    float rad;
    int hit;
    unsigned int i;
    HitSphere *col;
    float r0, r1, r2;
    float rx, ry, rz;
    float nx, ny, nz;
    unsigned int ang_x, ang_z;
    float vx, vz;

    /* SHC regalloc barrier */
    if (0U) { if (g_task_paused && (p = 0)) {} *(int *)g_task_paused = g_task_active_count; }
    if (g_system_demo_kind) rad = 1.9f;
    else rad = 1.2f;

    for (;;) { break; }
    p->age++;
    if (p->age > w->life) {
        if (p->flag94) {
            float pz = p->pz;
            float invz, sx, sy;
            if (pz < 0.0f) {
                goto kill;
            } else {
                invz = 1.0f / pz;
                sx = p->px * invz + 320.0f;
                sy = p->py * invz + 240.0f;
                if (sx > 660.0f) goto kill;
                /* SHC regalloc barrier */
                if (sy > 500.0f) { if (0U) { *(volatile float *)&g_task_paused = sy; *(volatile float *)&g_task_paused = sy; } for (;;) { break; } goto kill; }
            }
        }
        {
            float pz = p->pz;
            if (pz < -1.5f || pz > w->max_z) {
                if ((int)(rand_lfsr() - p->age) < 1536) goto kill;
            }
        }
    }

    wind = &g_wind_vector;
    hit = 0;
    i = 0;
    /* SHC regalloc barrier */
    if (0U) { *(volatile float *)&g_task_paused = 0.7f; *(volatile float *)&g_task_paused = 0.7f; *(volatile float *)&g_task_paused = 0.9f; *(volatile float *)&g_task_paused = 0.9f; *(volatile int *)&g_task_paused = (int)rand_lfsr_unit; *(volatile int *)&g_task_paused = 2; }
    for (; i < 2; i = i + 1) {
        Joint *joints = g_fighter_models[i].joints;
        if (g_fighters[i].active &&
            math_point_in_cylinder(&joints[3].x, &t->x, rad, w->min_y[i], w->max_y[i])) {
                int bone;
                col = g_particle_hit_spheres;
                hit_player = i ^ 1;
                bone = col->bone;
                while (bone >= 0) {
                    if (math_distance_3d(&joints[bone].x, &t->x) < col->radius) {
                        int idy = (int)(t->y - joints[bone].y);
                        int icr = (int)col->radius;
                        float dy = (float)idy;
                        float cr = (float)icr;
                        /* SHC regalloc barrier */
                        if (0U) { *(volatile int *)&g_task_paused = icr; *(volatile float *)&g_task_paused = cr; }
                        if (dy > cr * 0.7f) {
                            /* SHC regalloc barrier */
                            if (0U) { *(volatile float *)&g_task_paused = 0.7f; }
                            if (dy > cr * 0.9f) hit = 3;
                            else hit = 2;
                        } else {
                            hit = 1;
                        }
                        break;
                    }
                    col++;
                    bone = col->bone;
                }
                /* SHC regalloc barrier */
                if (0U) { *(volatile int *)&g_task_paused = (int)col + (int)col; }
                if (hit) {
                    i = 2;
                    if (t->y > 0.0499999933f) {
                        if ((unsigned int)hit > 1) {
                            if (hit == 3) p->vy = 0.0f;
                            else p->vy *= 0.8f;
                        }
                        { Petal *q = p;
                        q->rx += rand_lfsr_unit() * 0.6f;
                        q->rz += rand_lfsr_unit() * 0.2f;
                        q->vx *= -0.5f;
                        q->vz *= -0.5f; }
                    } else {
                        p->vx = 0.0f;
                        p->vz = 0.0f;
                    }
                }
            }
    }

    /* SHC regalloc barrier */
    if (0U) { *(volatile int *)&g_task_paused = (int)i + (int)i + (int)hit + (int)hit + (int)hit + (int)hit; *(volatile float *)&g_task_paused = rad; }
    r0 = rand_lfsr_unit();
    r1 = rand_lfsr_unit();
    r2 = rand_lfsr_unit();
    { Petal *q = p;
    ry = q->ry;
    if (0U) { *(volatile float *)&g_task_paused = ry; } /* SHC regalloc barrier */
    rz = q->rz;
    rx = q->rx;
    nx = rx + r0 * (133.0f / 4096.0f) + (99.0f / 4096.0f);
    ny = ry + r1 * (133.0f / 4096.0f) + (97.0f / 4096.0f);
    nz = rz + r2 * (133.0f / 4096.0f) + (93.0f / 4096.0f);
    ang_x = (unsigned int)(nx * 4095.0f) & 1023;
    ang_z = (unsigned int)(nz * 4095.0f) & 1023;
    /* SHC regalloc barrier */
    if (0U) { *(volatile int *)&g_task_paused = 1023; *(volatile int *)&g_task_paused = 1023; *(volatile int *)&g_task_paused = 1023; }
    if (0U) { math_get_last_cos(); *(volatile int *)&g_task_paused = (int)q; *(volatile int *)&g_task_paused = (int)ang_x + (int)ang_x; *(volatile int *)&g_task_paused = (int)ang_z + (int)ang_z; *(volatile float *)&g_task_paused = rz; } }

    if (hit_player == 2) {
        rx = wind->x;
        rz = wind->z;
    } else {
        Joint *j = g_fighter_models[hit_player].joints + 96;
        float d = math_hypot_2d(t->x - j->x, t->z - j->z) * 0.1f;
        d = 1.0f - d;
        if (d > 0.0f) {
            nx = g_fighters[hit_player].push_x * d + wind->x;
            nz = wind->z + g_fighters[hit_player].push_z * d;
        } else {
            nx = wind->x;
            nz = wind->z;
        }
    }

    { Petal *q = p;
    float ty;
    q->vx += rx * (1.0f / 128.0f);
    for (;;) { break; }
    q->vz += rz * (1.0f / 128.0f);
    ty = t->y;
    vx = q->vx;
    vz = q->vz;
    if (0U) { *(volatile float *)&g_task_paused = vx; } /* SHC regalloc barrier */
    if (ty > 0.08f) {
        unsigned int ax = ang_x >> 7;
        unsigned int az = (1024 - ang_z) >> 7;
        vx -= ((float)ax + 1.0f) * vx * (1.0f / 128.0f);
        vz -= ((float)az + 1.0f) * vz * (1.0f / 128.0f);
        if (0U) { *(volatile int *)&g_task_paused = ax; } /* SHC regalloc barrier */
    } else {
        if (vx > 0.016f || vx < -0.016f) vx *= (59.0f / 64.0f);
        if (vz > 0.016f || vz < -0.016f) vz *= (59.0f / 64.0f);
    } }

    if (!hit) {
        int a = (int)(vx * 1000.0f) & 0x80000000;
        int b = (int)(p->vx * 1000.0f) & 0x80000000;
        if (0U) { *(volatile int *)&g_task_paused = b; } /* SHC regalloc barrier */
        if (a != b) vx = 0.0f;
        {
            int c = (int)(vz * 1000.0f);
            int d = (int)(p->vz * 1000.0f);
            if (0U) { *(volatile int *)&g_task_paused = c; } /* SHC regalloc barrier */
            if ((c & 0x80000000) != (d & 0x80000000)) vz = 0.0f;
        }
        if (0U) { *(volatile float *)&g_task_paused = 1000.0f; } /* SHC regalloc barrier */
    }

    vy = p->vy;

    {
        vy += (rand_lfsr_unit() * 0.14f - (float)((((ang_x + ang_z) & 1023) * 12) >> 10) * 0.001f - 0.058999994f) * 0.5f;
        if (vy > 0.30399998f) vy = 0.30399998f;
        else if (vy < -0.016f) vy = -0.016f;
    }

    {
        float tx = t->x, ty = t->y, tz = t->z;
        if (0U) { *(volatile float *)&g_task_paused = tz + tz + tx; } /* SHC regalloc barrier */
        { Petal *q = p;
        q->vx = vx;
        q->vy = vy;
        q->vz = vz; }
        /* SHC regalloc barrier */
        if (0U) { *(volatile float *)&g_task_paused = 0.0149999995f; *(volatile float *)&g_task_paused = 0.0149999995f; *(volatile float *)&g_task_paused = 0.0149999995f; *(volatile float *)&g_task_paused = 0.0625f; *(volatile float *)&g_task_paused = 0.0625f; }
        if (vx > 0.0149999995f || vx < -0.0149999995f) t->x = tx + vx * 0.0625f;
        if (vz > 0.0149999995f || vz < -0.0149999995f) t->z = tz + vz * 0.0625f;
        if (vy > 0.0149999995f || vy < -0.0149999995f) t->y = ty - vy * 0.0625f;
    }

    y = t->y;
    if (y < 1.0f) {
        if (y < 0.0f) {
            p->alpha2 = 0;
        } else {
            float f = (float)p->alpha * (80.0f / 255.0f);
            unsigned int a = (unsigned int)((1.0f - y) * f);
            p->alpha2 = (unsigned char)a;
        }
    }

    if (y < 0.016f) {
        if (y > -0.5f && !p->flag94 && !ring_is_outside(t->x, t->z)) {
            if (y < -0.15f) {
                goto kill;
            } else {
                nx = 0.0f;
                {
                    float avx = fabsf(vx);
                    float avz = fabsf(vz);
                    if (avx > 0.016f || avz > 0.016f) {
                        if (0U) { *(volatile float *)&g_task_paused = avx; } /* SHC regalloc barrier */
                        t->y = 0.025999998f;
                        nz += rand_lfsr_unit();
                        nz -= floorf(nz);
                        p->vy = -2.3039998f;
                    } else {
                        t->y = 0.0f;
                        nz = 0.0f;
                        ny = p->ry;
                        p->vy = 0.0f;
                    }
                }
            }
        } else {
            p->alpha2 = 0;
            if (y < -0.7f) {
                Petal *q;
                if (++p->ground_cnt > 32) goto kill;
                nx = 0.0f;
                nz = (float)((unsigned int)((syTmrGenGetCount() & 127) - 64)) * (1.0f / 4096.0f);
                q = p;
                if (0U) math_sin_turns(0.0f); /* SHC regalloc barrier */
                q->vz = 0.0f;
                q->vy = 0.0f;
                q->vx = 0.0f;
            } else if (p->ground_cnt) {
                p->ground_cnt--;
            }
        }
    } else if (p->ground_cnt) {
        p->ground_cnt--;
    }

    if (p->ground_cnt) {
        p->alpha = (unsigned char)(255 - p->ground_cnt * 7);
    } else if (p->flag94) {
        t->age++;
        if (t->age < 40) {
            p->alpha = (unsigned char)((float)t->age * 6.3749998f);
        } else {
            p->alpha = 255;
        }
    }

    { Petal *q = p;
    q->rx = nx;
    q->ry = ny;
    q->rz = nz; }

    if (t->y > 0.0f) {
        unsigned int c = (int)(t->y * 20.0f);
        if (c > 255) c = 255;
        { Petal *q = p;
        q->offset_blue = (unsigned char)c;
        q->offset_green = (unsigned char)c;
        q->offset_red = (unsigned char)c; }
    } else {
        *(int *)&p->offset_blue = 0;
    }
    goto done;

kill:
    task_destroy(t, 0);
    return;
done:
    ;
}

void stage_petal_spawner_update(void)
{
    Task *t = g_task_current;
    Work *w = (Work *)g_task_current_work;
    int paused = g_task_paused;
    int special;
    int i;
    int limit;
    Vec4 v;
    Mat4 mat;
    int tries;
    int timer;

    special = (g_system_mode == 47 || g_system_mode == 71);
    if (0U) { *(volatile int *)&g_task_paused = special + special; } /* SHC regalloc barrier */

    for (i = 0; i < 2; i = i + 1) {
        Joint *j = g_fighter_models[i].joints;
        float low, top;
        top = (j + 4)->y + 0.4f;
        low = (j + 16)->y;
        if (top > low) {
            if (low > (j + 19)->y) low = (j + 19)->y;
            low -= 0.15f;
        } else {
            float tmp = low;
            low = top;
            top = tmp;
            if ((j + 19)->y > top) top = (j + 19)->y;
            top += 0.15f;
        }
        w->min_y[i] = low;
        w->max_y[i] = top;
        if (0) v.x = low; /* SHC regalloc barrier */
        if (0U) *(volatile float *)&v = 0.4f;
    }

    for (;;) { break; }
    timer = w->timer;
    limit = g_task_capacity;
    if (special) limit >>= 1;
    limit -= g_task_active_count;
    if (!paused && limit > 16) {
        w->timer = timer - 1;
        if (timer <= 0 || w->quiet) {
            Task *nt = task_create(4, 1, stage_petal_update, k_task_name_stage_petal);
            if (nt) {
                Petal *p = (Petal *)(nt + 1);
                g_task_active_count++;
                w->timer = (syTmrGenGetCount() & w->most) + w->kind;
                if (w->kind) w->timer += t->children / 8;
                if (special) {
                    nt->wait = 300;
                    nt->state = 2;
                    p->flag94 = 1;
                    w->timer += (rand() & 3) + 2;
                }
                w->fail_cnt = 0;
                if (!w->quiet && !p->flag94) {
                    CamData *cam = &g_camera_state;
                    float rnd = rand_lfsr_unit();
                    if (rnd > w->rate) {
                        float r = rand_lfsr_unit();
                        float a = rand_lfsr_unit();
                        float s, c;
                        r *= 17.0f;
                        a *= 0.222222224f;
                        a -= 0.111111112f;
                        s = math_sin_turns(a);
                        c = math_get_last_cos();
                        v.x = r * s;
                        v.z = -(r * c);
                        if (fabsf(a) < 28.0f / 360.0f) {
                            float rv = rand_lfsr_unit() * 2.0f;
                            v.y = rv + r * 0.47f;
                        } else {
                            v.y = rand_lfsr_unit() * 7.0f + 1.0f;
                        }
                    } else {
                        float r = rand_lfsr_unit();
                        float a = rand_lfsr_unit();
                        float s, c;
                        r *= 17.0f;
                        a *= 0.77777785f;
                        a -= 0.388888896f;
                        a += 0.5f;
                        s = math_sin_turns(a);
                        c = math_get_last_cos();
                        v.x = r * s;
                        v.z = -(r * c);
                        v.y = rand_lfsr_unit() * 8.0f + 1.0f;
                    }
                    v.w = 1.0f;
                    math_mtx_rot_zyx(mat.m, cam->cam_x, cam->cam_y, cam->cam_z);
                    mat.tx = cam->pos_x;
                    mat.ty = cam->pos_y;
                    mat.tz = cam->pos_z;
                    ld_ext((float (*)[4])mat.m);
                    ftrv((float *)&v, &nt->x);
                    if (0) rand_lfsr_unit(); /* SHC regalloc barrier */
                } else {
                    tries = 3;
                    if (special) {
                        nt->w = 1.0f;
                        nt->x = w->q.f.area_x - (float)(rand() & 0x7fff) * w->q.f.area_size * (1.0f / 32767.0f);
                        nt->y = w->q.f.area_y + (float)(rand() & 0x7fff) * (2.0f / 32767.0f);
                        nt->z = w->q.f.area_z + (float)(rand() & 0x7fff) * w->q.f.area_size * (1.0f / 32767.0f) - nt->x;
                    } else {
                        nt->y = (float)rand() * (8.0f / 32768.0f) + 1.0f;
                        nt->w = 1.0f;
                        do {
                            nt->x = (float)rand() * (36.0f / 32768.0f) - 18.0f;
                            nt->z = (float)rand() * (36.0f / 32768.0f) - 18.0f;
                            if (0) *(volatile float *)&v = (36.0f / 32768.0f); /* SHC regalloc barrier */
                        } while (fabsf(nt->x) > 10.0f || (fabsf(nt->z) > 10.0f && tries-- > 0));
                        if (0) *(volatile float *)&v = -18.0f; /* SHC regalloc barrier */
                    }
                }
                p->rz = (float)rand_lfsr() * (1.0f / 32767.0f);
                p->rx = (float)(unsigned int)(unsigned short)syTmrGetCount() * (1.0f / 65535.0f);
                p->ry = (float)(unsigned int)(unsigned short)syTmrGenGetCount() * (1.0f / 65535.0f);
                {
                    Wind *wind = &g_wind_vector;
                    p->vx = wind->x * (1.0f / 256.0f);
                    p->vy = (float)((((syTmrGetCount() & 63) + 31) << 4)) * 0.001f;
                    p->vz = wind->z * (1.0f / 256.0f);
                }
                p->table = w->table;
                p->ta_list = 2;
                p->rotation_mode = 1;
                p->point_count = 3;
                p->fade_ease = 1;
                p->own_points = 1;
                *(int *)&p->blue = -1;
                *(int *)&p->offset_blue = 0;
            } else {
                w->timer = 7;
                w->fail_cnt++;
            }
        }
    }

    w->max_z = -(float)w->fail_cnt * 0.5f + 13.0f;
    if (0U) { /* SHC regalloc barrier */
        int d1 = *(volatile int *)&v; *(volatile int *)&v = d1;
        { int d2 = *(volatile int *)&v; *(volatile int *)&v = d2; }
        { int d3 = *(volatile int *)&v; *(volatile int *)&v = d3; }
    }
    for (;;) { break; }
    if (!w->quiet) {
        unsigned int *q = g_vertex_buffer_desc + 2;
        unsigned int *sq;
        unsigned int rest;
        *(unsigned int *)0xff000038 = *(unsigned int *)0xff00003c = *q >> 24;
        sq = (unsigned int *)((*q & 0x03ffffff) | 0xe0000000);
        sq[0] = 0x8080008d;
        sq[1] = 0xcf400000;
        sq[2] = w->ta2;
        sq[3] = w->ta3;
        prefetch((void *)sq);
        sq += 8;
        rest = 0xfc000000;
        rest &= *q;
        rest |= (unsigned int)sq & 0x03ffffff;
        *q = rest;
    }
}

typedef struct { int unk_00[2]; unsigned unk_08; int unk_0C[4]; unsigned address; int unk_20[4]; int format; int unk_34[3]; } Image;
typedef struct {
    int unk_00[5];
    int palette[10];
    short width, height;
    int pixels[8];
} Picture;
typedef struct { int unk_00[56]; int stage; } Setup;
typedef struct { int unk_000[107]; int stage; int unk_1b0; int variant; } Match;

extern void task_run_all(void), wind_update_steady(void);
extern int archive_get_entry(int file, int index);
extern int lz_decompress(int from, Picture *to);
extern unsigned short scroll_load_texture(int width, int height, int kind, int one, int *pixels);
extern void palette_load(int *palette, int first, int count, int);
extern float stage_get_effect_load(void);
extern Setup g_system;
extern Image g_texture_table[];
extern int g_petal_quad_points;
extern int g_task_prewarming, g_task_run_count;
extern char k_task_name_stage_petal_spawner[];
extern char k_fmt_matrix_row_x[], k_fmt_matrix_row_y[], k_fmt_matrix_row_z[], k_fmt_matrix_row_w[];
extern Match g_match;
extern void debug_text_print_stub(char *fmt, ...);
extern void texture_free_stage_pages(void), wind_init_diagonal_reverse(void);
extern int task_pool_init(int base, int n), koi_create(int base, int file);
extern void water_create(int, int, int, float, float, float, float, float, float, int, int);
extern int stage_leaves_create(int, int, int, float, int);


int stage_petals_create(int base, int file)
{
    Work *w;
    int i, image;
    unsigned count;

    for (i = 0; i < (g_system.stage < 0 ? 6 : 1); i++) {
        Image *picture;
        Task *t = task_create(8, 1, stage_petal_spawner_update, k_task_name_stage_petal_spawner);
        w = (Work *)(t + 1);
        if (!i) {
            Picture *to = (Picture *)((base & ~31) - ((int)&((Picture *)0)->pixels & 31) + 64);
            int size = lz_decompress(archive_get_entry(file, 0), to);
            base = size + (int)to;
            { unsigned short id = scroll_load_texture(to->width * 4, to->height, 1280, 1, to->pixels); image = id; }

            palette_load(to->palette, 336, 16, 0);
        }
        w->table = &g_petal_quad_points;
        picture = &g_texture_table[image];
        w->image = picture;
        w->ta2 = picture->format | 0x94b1a0c0;
        w->ta3 = picture->address >> 3 & 0x1fffff | 0x2aa00000;
        if (g_system.stage < 0) {
            w->kind = 0;
            w->most = 1;
            w->life = 300;
            w->rate = 0.65f;
            count = 245;
        } else {
            w->kind = 4;
            w->most = 15;
            w->life = 45;
            w->rate = 0.4f;
            count = (unsigned)((1.0f - stage_get_effect_load() * 0.2f) * 62.0f);
        }
    }
    w->quiet = 1;
    g_task_prewarming = 1;
    wind_update_steady();
    for (i = (int)count; i > 0; i--) {
        g_task_run_count = 0;
        task_run_all();
    }
    g_task_prewarming = 0;
    w->quiet = 0;
    if (0U) { g_task_run_count = w->quiet; } /* SHC regalloc barrier */
    return base;
}

void stage_petals_create_in_area(int image, int palette, int unused, int count, AreaQuad *quad, void *table)
{
    Image *picture = &g_texture_table[image];
    Task *saved = g_task_current;
    struct { unsigned pad; unsigned u; } ta3;
    Task *tasks[8];
    int i;

    ta3.u = ((picture->address >> 3) & 0x1fffff) | picture->unk_08 | (palette << 21);
    for (i = 0; i < 8; i++) {
        Task *t = task_create(8, 1, stage_petal_spawner_update, k_task_name_stage_petal_spawner);
        tasks[i] = t;
        if (t != 0) {
            Work *w = (Work *)(t + 1);
            w->table = table;
            w->image = picture;
            w->ta2 = picture->format | 0x94b1a0c0;
            w->ta3 = ta3.u;
            w->kind = 0;
            w->most = 1;
            w->life = 300;
            w->rate = 0.01f;
            w->q.quad = *quad;
        }
    }
    count /= 32;
    while (count-- > 0) {
        for (i = 0; i < 7; i++) {
            if (tasks[i] != 0) {
                typedef struct { Task hdr; Work work[1]; } SubTaskArr;
                Work *w;
                g_task_current = tasks[i];
                g_task_current_work = ((SubTaskArr *)g_task_current)->work;
                w = (Work *)(g_task_current + 1);
                w->quiet = 1;
                stage_petal_spawner_update();
                w->quiet = 0;
            }
        }
    }
    g_task_current = saved;
}

void debug_print_matrix(int x, int y, float *m)
{
    debug_text_print_stub(k_fmt_matrix_row_x, x, y++, m[0], m[4], m[8], m[12]);
    debug_text_print_stub(k_fmt_matrix_row_y, x, y++, m[1], m[5], m[9], m[13]);
    debug_text_print_stub(k_fmt_matrix_row_z, x, y++, m[2], m[6], m[10], m[14]);
    debug_text_print_stub(k_fmt_matrix_row_w, x, y, m[3], m[7], m[11], m[15]);
}

int stage_emperors_garden_setup(int base, int file)
{
    int p, n, sec6;
    float s, c;

    texture_free_stage_pages();
    wind_init_diagonal_reverse();
    n = 70;
    if (g_system_demo_kind < 0) n = 253;
    p = task_pool_init(base, n);
    if (0) { p = n; } /* SHC regalloc barrier */
    for (;;) { break; }
    p = koi_create(p, file);
    sec6 = archive_get_entry(file, 6);
    s = math_sin_turns(0.4f);
    c = math_get_last_cos();
    s *= 0.0005f;
    c *= 0.0005f;
    water_create(sec6, 70, 16, s, c, 0.4f, 0.03f, 0.01f, 0.0f, 0x94000000, 0);
    if (g_match.variant != 0 || g_match.stage == 19) {
        p = stage_leaves_create(p, file, 0, -0.6f, 21);
    } else {
        palette_load((int *)archive_get_entry(file, 7), 384, 16, 0);
        p = stage_petals_create(p, file);
    }
    return p;
}
