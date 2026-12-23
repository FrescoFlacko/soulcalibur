/* @unit 8c07afa0-8c07bb20 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth, id, unk_12;
    int unk_14;
    void (*run)(void);
    int unk_1C;
    Vec4 pos;                           /* 0x20 */
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
typedef struct {
    int unk_00[3];
    int texture;                        /* 0x0C */
    int unk_10[13];
    unsigned life;                      /* 0x44 */
    float chance, height;               /* 0x48 */
    float low[2], high[2];              /* 0x50 */
    int deep;                           /* 0x60 */
    float floor;                        /* 0x64 */
} Source;
typedef struct {
    float a, b, c;
    short kind; char unk_0E, unk_0F;
    char unk_10, unk_11, unk_12;
    unsigned char shade;                /* 0x13 */
    Source *source;                     /* 0x14 */
    unsigned char blue, green, red, alpha;      /* 0x18 */
    unsigned unk_1C;
    int unk_20[2];
    float height;
    int unk_2C;
    void *shape;                        /* 0x30 */
    char unk_34[68];
    float x, y, z;                      /* 0x78 */
    int unk_84;
    unsigned rest;                      /* 0x88 */
    int age;                            /* 0x8C */
    int unk_90;
    int texture;                        /* 0x94 */
} Leaf;
typedef struct { float xx, xy, xz, xw, yx, yy, yz, yw, zx, zy, zz, zw, x, y, z, w; } Place;
typedef struct { int index; float depth; int unk_08[2]; } Hit;
typedef struct { int active; char unk_04[0x86d8]; } Player;
typedef struct { Place *bones; char unk_04[17880]; } Body;
typedef struct { char unk_0000[0x414]; float x, y, z; char unk_0420[0x86dc - 0x420]; } Mover;
extern Task *g_task_current;
extern Leaf *g_task_current_work;
extern Hit g_particle_hit_spheres[];
extern Player g_fighters_active[2];
extern Body g_fighter_model_bones[2];
extern Mover g_fighters[2];
extern int g_system_demo_kind;
extern Vec3 g_wind_vector;
extern int syTmrGenGetCount(void), rand_lfsr(void), rand(void);
extern float rand_lfsr_unit(void);
extern int ring_is_outside(float x, float z);
extern void task_destroy(Task *, int);
extern int math_point_in_cylinder(float *at, float *point, float radius, float low, float high);
extern float math_distance_3d(float *, float *);

#define MILLI(n) ((n) * 0.001f)

/* A leaf on its way: it drifts, runs into the fighters, and lands. */
void stage_leaf_update(void)
{
    unsigned covered;
    int part;
    int inside;
    Task *t = g_task_current;
    Leaf *d = g_task_current_work;
    Source *s = (Source *)(t->parent + 1);
    float vz;
    int who = 2;
    unsigned u;
    float ax;
    unsigned i;
    float reach = g_system_demo_kind ? 2.4f : 1.2f;
    Vec3 *wind;
    float x;
    float b;
    float vx;
    float vy;
    float a;
    float y;
    unsigned state;
    float z;
    float h;
    float wx;
    float wz;
    unsigned v;
    unsigned col;
    float c;
    float az;

    s->texture = d->texture;
    d->age++;
    if (d->age > s->life) {
        float h = d->height;
        if (h < -1.5f || h > s->height) {
            if (rand_lfsr() - d->age < 0x600) goto end;
        }
    }
    wind = &g_wind_vector;
    state = 0;
    for (i = 0; i < 2; i++) {
        Place *bones = g_fighter_model_bones[i].bones;
        if (g_fighters_active[i].active && math_point_in_cylinder(&bones[3].x, &t->pos.x, reach, s->low[i], s->high[i])) {
            Hit *hit;
            int bone;
            who = i ^ 1;
            for (hit = g_particle_hit_spheres, bone = hit->index; bone >= 0; hit++, bone = hit->index) {
                if (math_distance_3d(&bones[bone].x, &t->pos.x) < hit->depth) {
                    int above = t->pos.y - bones[bone].y;
                    int size = hit->depth;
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
                        if (state == 3) d->y = 0.0f;
                        else d->y *= 0.8f;
                    }
                    d->a = d->a + rand_lfsr_unit() * 0.6f;
                    d->c += rand_lfsr_unit() * 0.2f;
                    d->x *= -0.5f;
                    d->z *= -0.5f;
                } else {
                    d->x = 0.0f;
                    d->z = 0.0f;
                }
            }
        }
    }
    vx = rand_lfsr_unit();
    vy = rand_lfsr_unit();
    vz = rand_lfsr_unit();
    a = d->a;
    b = d->b;
    c = d->c;
    a = a + vx * 0.031005859375f + 0.009521484375f;
    b = b + vy * 0.031005859375f + 0.006591796875f;
    c = c + vz * 0.031005859375f + 0.003173828125f;
    u = (unsigned)(a * 4095.0f) & 1023;
    v = (unsigned)(c * 4095.0f) & 1023;
    if (who == 2) {
        wx = wind->x;
        wz = wind->z;
        ax = fabsf(wx);
        az = fabsf(wz);
    } else {
        wx = g_fighters[who].x;
        wz = g_fighters[who].z;
    }
    d->x = d->x + wx * 0.01f;
    d->z = d->z + wz * 0.01f;
    y = t->pos.y;
    vx = d->x;
    vz = d->z;
    if (y > 0.08f) {
        unsigned p = u >> 7;
        unsigned q = (1024 - v) >> 7;
        vx -= (p + 1.0f) * vx * 0.0078125f;
        vz -= (q + 1.0f) * vz * 0.0078125f;
    } else {
        if (vx > 0.016f || vx < -0.016f) vx *= 0.921875f;
        if (vz > 0.016f || vz < -0.016f) vz *= 0.921875f;
    }
    if (!state) {
        unsigned sign = 0x80000000;
        int p, q;
        part = vx * 1000.0f;
        p = part;
        q = d->x * 1000.0f;
        p &= sign;
        q &= sign;
        if (p != q) vx = 0.0f;
        p = vz * 1000.0f;
        q = d->z * 1000.0f;
        p = p & sign;
        q &= sign;
        if (p != q) vz = 0.0f;
    }
    vy = d->y;
    vy += rand_lfsr_unit() * 0.127f - ((((u + v) & 1023) * 10) >> 10) * 0.001f + MILLI(-55);
    if (t->pos.y < 0.5f && vy < d->y && rand_lfsr_unit() < 0.05f) vy = d->y + (vy - d->y) * 3.0f;
    if (vy > MILLI(752)) vy = MILLI(752);
    else if (vy < MILLI(-48)) vy = MILLI(-48);
    x = t->pos.x;
    y = t->pos.y;
    z = t->pos.z;
    d->x = vx;
    d->y = vy;
    d->z = vz;
    if (vx > MILLI(15) || vx < MILLI(-15)) t->pos.x = x + vx * 0.0625f;
    if (vz > MILLI(15) || vz < MILLI(-15)) t->pos.z = z + vz * 0.0625f;
    if (vy > MILLI(15) || vy < MILLI(-15)) t->pos.y = y - vy * 0.0625f;
    y = t->pos.y;
    if (y < 1.0f) {
        covered = ring_is_outside(t->pos.x, t->pos.z);
        inside = covered;
        if (inside || y < 0.0f) d->shade = 0;
        else {
            float g = d->alpha * (100.0f / 255.0f);
            unsigned n;
            n = (1.0f - y) * g;
            d->shade = n;
        }
    }
    if (y < 0.016f) {
        if (!inside && y > -0.5f) {
            if (y < -0.15f) goto end;
            a = 0.0f;
            vx = fabsf(vx);
            vz = fabsf(vz);
            if (vx > MILLI(40) || vz > MILLI(40)) {
                unsigned r;
                t->pos.y = MILLI(26);
                r = rand_lfsr();
                a += ((r & 255) + 66) * 0.000244140625f;
                r = (r >> 8) & 127;
                c += (r + 66) * 0.000244140625f;
                if (!d->rest) {
                    if (vx > MILLI(180)) d->x = d->x * 0.35f;
                    if (vz > MILLI(180)) d->z = d->z * 0.35f;
                    d->rest++;
                }
                if ((rand() & 32767) * 0.00003051851f < 0.19f) {
                    switch (rand_lfsr() & 3) {
                    case 0: d->x = -(d->x * 3.0f); break;
                    case 1: d->z += d->x * 3.0f; break;
                    case 2: d->z -= d->x * 3.0f; break;
                    case 3: d->x *= 0.08f; break;
                    }
                }
                if (rand_lfsr_unit() < 0.19f) {
                    switch (rand() & 3) {
                    case 0: d->z = -(d->z * 3.0f); break;
                    case 1: d->x += d->z * 3.0f; break;
                    case 2: d->x -= d->z * 3.0f; break;
                    case 3: d->z *= 0.08f; break;
                    }
                }
                d->y = MILLI(-2304);
            } else {
                t->pos.y = 0.0f;
                c = 0.0f;
                b = d->b;
                d->x *= 0.1f;
                d->z = d->z * 0.1f;
                d->y = 0.0f;
            }
        } else {
            d->shade = 0;
            if (!s->deep) {
                if (y < s->floor) {
                    if (++d->rest > 32) goto end;
                    a = 0.0f;
                    c = (unsigned)((syTmrGenGetCount() & 127) - 64) * 0.000244140625f;
                    d->x = d->y = d->z = 0.0f;
                } else if (d->rest) d->rest = d->rest - 1;
            } else if (y < 0.0f) {
                x = y * 102.4f + 255.0f;
                if (x < 1.0f) goto end;
                d->alpha = (int)x;
            }
        }
    } else if (d->rest) d->rest--;
    col = 255;
    if (d->rest) d->alpha = -((char)d->rest * 7) + col;
    d->a = a;
    d->b = b;
    d->c = c;
    y = t->pos.y;
    if (y > 2.0f) {
        y -= 2.0f;
        if (y > 20.0f) y = 20.0f;
        col = 255.0f - y * 6.4f;
        goto paint;
    }
    if (y > 0.5f) {
paint:
        d->green = d->blue = col;
        d->red = col;
    } else if (s->deep) {
        if (y < 0.0f) y = 0.0f;
        col = 255.0f - (0.5f - y) * 100.0f;
        d->blue = col;
        d->green = col;
        d->red = col;
        goto done;
    }
done:
    return;
end:
    task_destroy(t, 0);
}
