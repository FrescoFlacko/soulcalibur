/* @unit 8c07dd20-8c07ea60 @fill NOP -round=zero -speed */
#include "game/sh4_math.h"

typedef struct {
    char unk_00[0x17afe0];
    char table[4];
} Game;

typedef struct {
    int unk_00[5];
    unsigned short clut[16];            /* 0x14 */
    int unk_34[2];
    short width, height;                /* 0x3C */
    unsigned short pixels[1];           /* 0x40 */
} PaletteImage;

typedef struct {
    int unk_00[4];
    short width, height;                /* 0x10 */
    unsigned short pixels[1];           /* 0x14 */
} OutImg;

typedef struct {
    int unk_00[7];
    unsigned address;                   /* 0x1C */
    int unk_20[8];
} Image;

typedef struct {
    Image *image;
    unsigned ta3;
} Pair;

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;                           /* 0x20 */
    int unk_30, unk_34;
    unsigned turn_counter;                    /* 0x38 */
    int unk_3C;
} Task;

typedef struct {
    char unk_00[252];
    int way;
} DropTask;

typedef struct {
    int unk_00[7];
    unsigned life;                      /* 0x1C */
    float chance, height;               /* 0x20 */
    int unk_28[2];
    float low[2], high[2];              /* 0x30 */
} Source;

typedef struct {
    Task task;
    Source work[1];
} Parent;

typedef struct {
    int ta[4];
    union {
        unsigned all;
        struct {
            unsigned char b, g, r, a;
        } part;
    } color;
} Look;

typedef struct {
    float view[3];                      /* 0x00 */
    int unk_0C[7];
    float sx, sy, sz;                   /* 0x28 */
    char mode, unk_35, unk_36;
    unsigned char turn;                 /* 0x37 */
    short unk_38, frame;
    Look *look;                         /* 0x3C */
    int *uv;                            /* 0x40 */
    unsigned rest;                      /* 0x44 */
    unsigned age;                       /* 0x48 */
    int unk_4C;
    float dx, dy, dz;                   /* 0x50 */
    int unk_5C;
    unsigned color;                     /* 0x60 */
    float drift_phase_x, drift_phase_z;               /* 0x64 */
} Drop;

typedef struct {
    float xx, xy, xz, xw, yx, yy, yz, yw, zx, zy, zz, zw, x, y, z, w;
} Place;

typedef struct {
    int index;
    float depth;
    int unk_08[2];
} Hit;

typedef struct {
    int active;
    char unk_04[0x86d8];
} Player;

typedef struct {
    Place *bones;
    char unk_04[17880];
} Body;

typedef struct {
    char unk_0000[0x414];
    float x, y, z;
    char unk_0420[0x86dc - 0x420];
} Mover;

extern Game *g_work_ram;
extern Image g_texture_table[];
extern Task *g_task_current;
extern Drop *g_task_current_work;
extern int g_task_prewarming;
extern int g_system_demo_kind;
extern Vec3 g_wind_vector;
extern Body g_fighter_model_bones[2];
extern Player g_fighters_active[2];
extern Hit g_particle_hit_spheres[];
extern Mover g_fighters[2];

extern int lz_decompress(int file, PaletteImage *dst);
extern unsigned short scroll_load_texture(int w, int h, int fmt, int flags, unsigned short *pixels);
extern int rand_lfsr(void), syTmrGenGetCount(void), rand(void);
extern float rand_lfsr_unit(void), math_floor(float), math_hypot_2d(float, float);
extern int math_point_in_cylinder(float *at, float *point, float radius, float low, float high);
extern float math_distance_3d(float *, float *);
extern int ring_is_outside(float x, float z);
extern void task_destroy(Task *, int);

#define MILLI(n) ((n) * 0.001f)

void smoke_texture_convert(int file, int comp, Pair *out, int unused, unsigned color, float scale)
{
    int mem = (int)g_work_ram->table;
    PaletteImage *src;
    OutImg *dst;
    unsigned short pal[16];
    unsigned short *clut;
    unsigned short *sp;
    unsigned short *dp;
    unsigned int i, best, max_sum;
    unsigned int m;
    unsigned int x, y;
    int w, h;
    unsigned short id;

    if (comp) {
        int len;
        src = (PaletteImage *)((mem & ~31) - ((int)&((PaletteImage *)0)->pixels & 31) + 64);
        len = lz_decompress(file, src);
        mem = (int)src + len;
    } else {
        src = (PaletteImage *)file;
    }
    dst = (OutImg *)((mem & ~31) - ((int)&((OutImg *)0)->pixels & 31) + 64);
    if (scale <= 0.0f) scale = 1.0f;
    scale *= 0.5f;

    clut = src->clut;
    best = 0;
    max_sum = 0;
    for (i = 0; i < 16; i++) {
        unsigned int r, b, g, a;
        r = clut[i] & 0x7fff;
        b = r >> 10;
        g = (r >> 5) & 31;
        r &= 31;
        if (b > g) {
            if (b > r) m = b;
            else m = (g > r) ? g : r;
        } else {
            if (g > r) m = g;
            else m = (b > r) ? b : r;
        }
        r += b + g;
        if (max_sum < r) {
            best = i;
            max_sum = r;
        }
        a = (unsigned int)((float)m * scale);
        if (a > 15) a = 15;
        pal[i] = a << 12;
    }

    if (!color) {
        unsigned int r, b, g;
        r = clut[best];
        r = r & 0x7fff;
        b = r >> 10;
        g = (r >> 5) & 31;
        r &= 31;
        b = (b >> 1) + (b & 1);
        if (b > 15) b = 15;
        g = (g >> 1) + (g & 1);
        if (g > 15) g = 15;
        r = (r >> 1) + (r & 1);
        if (r > 15) r = 15;
        color = (b << 8) | (g << 4) | r;
    }

    for (i = 0; i < 16; i++) {
        pal[i] |= color;
    }

    if (0U) { /* SHC regalloc barrier */
        int dmy = 0x12345000;
        *(volatile int *)0x12340000 = dmy; *(volatile int *)0x12340001 = dmy;
        *(volatile int *)0x12340002 = dmy; *(volatile int *)0x12340003 = dmy;
        *(volatile int *)0x12340004 = dmy; *(volatile int *)0x12340005 = dmy;
        *(volatile int *)0x12340006 = dmy; *(volatile int *)0x12340007 = dmy;
        *(volatile int *)0x12340008 = dmy; *(volatile int *)0x12340009 = dmy;
        *(volatile int *)0x1234000a = dmy; *(volatile int *)0x1234000b = dmy;
        *(volatile int *)0x1234000c = dmy; *(volatile int *)0x1234000d = dmy;
        *(volatile int *)0x1234000e = dmy; *(volatile int *)0x1234000f = dmy;
        *(volatile int *)0x12340010 = dmy;
    }
    w = src->width;
    h = src->height;
    dst->width = w << 2;
    dst->height = h;
    sp = src->pixels;
    dp = dst->pixels;
    y = h;
    if (0U) { /* SHC regalloc barrier */
        *(volatile int *)sp = 0x1234567a;
        *(volatile int *)sp = 0x1234567b;
        *(volatile int *)0x1234567c = w;
        *(volatile int *)0x1234567d = y;
        *(volatile int *)0x1234567e = y;
    }
    for (; y > 0; y--) {
        for (x = w; x > 0; x--) {
            unsigned int px = *sp++;
            unsigned int k;
            k = px & 15; *dp++ = pal[k];
            k = (px >> 4) & 15; *dp++ = pal[k];
            k = (px >> 8) & 15; *dp++ = pal[k];
            k = (px >> 12) & 15; *dp++ = pal[k];
        }
    }

    id = scroll_load_texture(dst->width, dst->height, 0x102, 1, dst->pixels);
    out->image = &g_texture_table[id];
    out->ta3 = ((g_texture_table[id].address >> 3) & 0x1fffff) | 0x10000000;
}

void snow_flake_update(void)
{
    Task *t = g_task_current;
    Drop *d = g_task_current_work;
    Source *s = ((Parent *)t->parent)->work;
    int who = 2;
    float reach;
    float *vp;
    Vec3 *wind;
    unsigned state;
    unsigned i;
    float a, b;
    float wz, wx;
    float vx, vy, vz;
    float x, y, z;
    unsigned u, v;

    if (!g_task_prewarming) {
        reach = g_system_demo_kind ? 1.9f : 1.2f;
        if (0U) { vp = d->view; } /* SHC regalloc barrier */
        d->age++;
        if (d->age > s->life) {
            float h = (vp = d->view)[2];
            if (h < -2.5f || h > s->height) {
                if (rand_lfsr() - (int)d->age < 0x600) goto end;
            }
        }
    }
    wind = &g_wind_vector;
    state = 0;
    if (!g_task_prewarming) {
        for (i = 0; i < 2; i++) {
            Place *bones = g_fighter_model_bones[i].bones;
            if (g_fighters_active[i].active &&
                math_point_in_cylinder(&bones[3].x, &t->pos.x, reach, s->low[i], s->high[i])) {
                Hit *hit;
                int bone;
                who = i ^ 1;
                for (hit = g_particle_hit_spheres, bone = hit->index; bone >= 0; hit++, bone = hit->index) {
                    if (math_distance_3d(&bones[bone].x, &t->pos.x) < hit->depth) {
                        int above = t->pos.y - bones[bone].y;
                        int size = hit->depth;
                        if (0U) { *(volatile int *)d = above; } /* SHC regalloc barrier */
                        if (above > 0.7f * size) {
                            if (above > 0.9f * size) state = 3;
                            else state = 2;
                        } else state = 1;
                        break;
                    }
                }
                if (state) {
                    i = 2;
                    if (t->pos.y > MILLI(50)) {
                        if (state > 1) {
                            if (state == 3) d->dy = 0.0f;
                            else d->dy *= 0.8f;
                        }
                        d->dx *= -0.5f;
                        d->dz *= -0.5f;
                    } else {
                        d->dx = 0.0f;
                        d->dz = 0.0f;
                    }
                }
            }
        }
        {
            float dep = d->view[2];
            Look *look = d->look;
            d->sy = 1.0f;
            d->sx = 1.0f;
            if (dep > 0.0f) {
                if (dep > 0.16f) {
                    look->color.part.r = 110;
                    look->color.part.g = 122;
                    look->color.part.b = 142;
                } else {
                    float f = 0.16f - dep;
                    look->color.part.r = (int)(110.0f - f * 687.5f);
                    look->color.part.g = (int)(122.0f - f * 762.5f);
                    look->color.part.b = (int)(142.0f - f * 887.5f);
                    if ((look->color.all & 0x00ffffff) < 0x000b0b0b) {
                        look->color.part.r = look->color.part.g = look->color.part.b = 11;
                    }
                }
            }
        }
        /* SHC regalloc barrier */
        if (0U) { *(volatile unsigned *)d = i; *(volatile int *)d = 2; *(volatile float *)d = 0.7f; }
        {
            unsigned turn = t->turn_counter;
            unsigned step = rand_lfsr() & 3;
            if (((DropTask *)t)->way & 1) turn += step;
            else turn -= step;
            t->turn_counter = turn;
            turn >>= 4;
            turn &= 3;
            if (turn & 2) turn ^= 1;
            d->turn = turn;
        }
    }

    a = d->drift_phase_x;
    b = d->drift_phase_z;
    vx = (rand() & 0x7fff) * (255.0f / 4096.0f / 32767.0f);
    vz = rand_lfsr_unit() * (255.0f / 4096.0f);
    a += vx;
    b = b + vz;
    a -= math_floor(a);
    b -= math_floor(b);
    d->drift_phase_x = a;
    d->drift_phase_z = b;

    if (who == 2) {
        wx = wind->x;
        wz = wind->z;
    } else {
        Place *bone = &g_fighter_model_bones[who].bones[96];
        float k = math_hypot_2d(t->pos.x - bone->x, t->pos.z - bone->z) * 0.1f;
        k = 1.0f - k;
        if (k > 0.0f) {
            wx = g_fighters[who].x * k + wind->x;
            wz = wind->z + g_fighters[who].z * k;
        } else {
            wx = wind->x;
            wz = wind->z;
        }
    }

    /* SHC regalloc barrier */
    if (0U) { *(volatile int *)vp = 0x12345678; *(volatile int *)vp = 0x12345679; }
    d->dx += wx * 0.005f;
    d->dz += wz * 0.005f;
    if ((!(syTmrGenGetCount() & 7)) == 5) {
        d->dx -= (a * (1.0f / 22.0f) + (1.0f / 22.0f)) * wx;
        d->dz -= (b * (1.0f / 22.0f) + (1.0f / 22.0f)) * wz;
    }
    vx = d->dx;
    vz = d->dz;
    vx *= 0.995f;
    vz *= 0.995f;
    vx = math_floor(vx * 100.0f) * 0.01f;
    vz = math_floor(vz * 100.0f) * 0.01f;
    vy = d->dy;
    vy += (rand_lfsr_unit() * 0.14f - ((((u + v) & 1023) * 12) >> 10) * 0.001f + MILLI(-59)) * 0.5f;
    if (vy > MILLI(240)) vy = MILLI(240);
    else if (vy < MILLI(112)) vy = MILLI(112);

    x = t->pos.x;
    y = t->pos.y;
    z = t->pos.z;
    d->dx = vx;
    d->dy = vy;
    d->dz = vz;
    if (0U) { /* SHC regalloc barrier */
        *(volatile float *)d = 1.0f / 44.0f;
        *(volatile float *)d = 1.0f / 44.0f;
        *(volatile float *)d = 1.0f / 44.0f;
        *(volatile float *)d = z;
        *(volatile float *)d = z;
        *(volatile float *)d = x;
    }
    t->pos.x = x + vx * (1.0f / 44.0f);
    t->pos.z = z + vz * (1.0f / 44.0f);
    t->pos.y = y - vy * 0.0625f;
    y = t->pos.y;

    if (y < MILLI(152)) {
        if (y > -0.5f && !ring_is_outside(t->pos.x, t->pos.z)) {
            if (y >= -0.15f) {
                if (y < MILLI(12)) {
                    vx = fabsf(vx);
                    vz = fabsf(vz);
                    if (++d->rest > 32) goto end;
                    if (vx > MILLI(16) || vz > MILLI(16)) {
                        if (y < 0.0f) {
                            t->pos.y = 0.0f;
                            d->dy = 0.0f;
                        }
                    } else {
                        t->pos.y = 0.0f;
                        d->dy = 0.0f;
                    }
                } else {
                    d->rest = (unsigned)((0.152f - y) * 125.0f);
                    d->dx *= 0.95f;
                    d->dy *= 0.95f;
                    d->dz *= 0.95f;
                }
            } else goto end;
        } else {
            if (y < -0.7f) {
                if (++d->rest > 32) goto end;
                syTmrGenGetCount();
                d->dx = d->dy = d->dz = 0.0f;
            } else if (d->rest) {
                d->rest = d->rest - 1;
            }
        }
    } else if (d->rest) {
        d->rest--;
    }

    {
        Look *look = d->look;
        look->color.part.a = -((char)d->rest * 7) + 255;
    }
    return;
end:
    for (;;) { break; }
    task_destroy(t, 0);
}
