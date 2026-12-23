/* @unit 8c07f340-8c07fd60 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct {
    int unk_00[5];
    float angle;                        /* 0x14 */
    int unk_18[3];
    Vec4 *ring;                         /* 0x24 */
    int unk_28[3];
    char part[8];                       /* 0x34 */
    float depth_scale;
    int unk_40[3];
    unsigned char unk_4C, unk_4D, red, alpha;
    Vec4 *frames;                       /* 0x50 */
    float phase, rate, glow, size[2];   /* 0x54 */
    int index;                          /* 0x68 */
} Halo;
typedef struct { int unk_00[20]; int hidden[18]; float angle; int unk_9C[3]; int away; } Fire;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth;              /* 0x0C */
    short id, life;                     /* 0x10 */
    int unk_14;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;
    int unk_30, unk_34, unk_38, unk_3C;
    Fire work[1];
} Task;
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern float rand_lfsr_unit(void);
extern int rand(void);

typedef struct {
    int kind;
    float size, rate, life;             /* 0x04 */
    Vec4 at;                            /* 0x10 */
    int unk_20[6];
    short unk_38, frame;                /* 0x38 */
    int unk_3C[2];
    float spin;                         /* 0x44 */
    float dx, dy, dz;                   /* 0x48 */
    float phase;                        /* 0x54 */
    Vec4 middle;                        /* 0x58 */
    union { int all; struct { unsigned char b, g, r, a; } part; } color; /* 0x68 */
    float time;                         /* 0x6C */
} Ember;
typedef struct { int parameter; float x, y, z; float bx, by, bz; float cx, cy, cz; float dx, dy; int unk_30[4]; } Sprite;
typedef struct { int parameter, isp, tsp, texture, base, offset, unk_18[2]; } Header;
extern Task *g_task_current;
extern char k_task_name_fountain_spray_split[];
extern Ember *g_task_current_work;
extern void fountain_spray_update(void);
extern float math_sin_turns(float), math_get_last_cos(void);
extern void mem_copy_blocks32(float *from, float *to, int size);
#define R() (rand() & 0x7fff)

extern char g_view_matrix[], g_vec4_origin[];
extern Vec4 g_stage_effect_depth;
extern void math_load_matrix_and_translate(char *, char *), render_unpack_uv16(Vec4 *, char *);
extern float math_floor(float);

void fountain_view_task(void)
{
    math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);
}

/* Lays out twelve points in a ring that waves up and down. */
void fountain_ripple_shape_ring(Vec4 *v, float size)
{
    float s, c, at;
    for (at = 0.0f; at < 1.0f; at += 0.08333333f) {
        fsca((int)(at * 65535.0f), &s, &c);
        v->x = s * size;
        v->z = c * size;
        v->y = math_sin_turns(at * 3.0f + size) * 0.035f;
        v->w = 1.0f;
        v++;
    }
}

/* Two rings of light around a fire, one inside the other, that grow and fade. */
void fountain_ripple_update(void)
{
    Task *t = g_task_current;
    Halo *h = (Halo *)g_task_current_work;
    Fire *fire = t->parent->work;
    float a, k;
    if (fire->hidden[h->index]) {
        t->id = 0;
        return;
    }
    t->id = 5;
    a = h->phase;
    a += h->rate + rand_lfsr_unit() * 0.03f;
    if ((int)a >= 16) a -= 16.0f;
    h->phase = a;
    render_unpack_uv16(&h->frames[(int)a], h->part);
    h->depth_scale = g_stage_effect_depth.x * 1.02f;
    h->size[0] += 0.05f;
    h->size[1] += 0.025f;
    fountain_ripple_shape_ring(h->ring, h->size[0]);
    fountain_ripple_shape_ring(h->ring + 12, h->size[1]);
    a = h->angle;
    if (t->unk_3C) a += (rand_lfsr_unit() * 0.2f + 0.9f) * 0.0021505375f;
    else a -= (rand_lfsr_unit() * 0.2f + 0.9f) * 0.0021505375f;
    h->angle = a - math_floor(a);
    k = h->glow;
    if (k < 0.25f) k += 0.05f; else k += 0.0035714284f;
    if (k > 0.5f) {
        h->size[0] = 2.3f;
        h->size[1] = 2.1f;
        k = 0.0f;
    }
    h->glow = k;
    k = math_sin_turns(k) * 200.0f;
    h->alpha = h->red = (int)k;
}

/* Throws off embers around the task's parent. */
void fountain_spray_split(void)
{
    Task *t = g_task_current, *n;
    Ember *e;
    Fire *fire;
    int i, count;
    float x, z, s;
    g_task_current = t->parent;
    count = rand() % 1 + 1;
    for (i = 0; i < count; i++) {
        n = task_create(7, 0, fountain_spray_update, k_task_name_fountain_spray_split);
        if (n) {
        mem_copy_blocks32(&t->x, &n->x, 240 - (int)&((Task *)0)->x / (int)sizeof(char));
        e = (Ember *)n->work;
        fire = g_task_current->work;
        x = math_sin_turns(R() * 0.000018311105f + fire->angle);
        z = math_get_last_cos();
        s = R() * 0.000018311105f + 0.4f;
        x *= s;
        z *= s;
        e->dx = x * (R() * 0.000021362956f + 0.2f) * 0.14285714f;
        e->dy = (rand_lfsr_unit() * 0.65f + 0.3f) * 0.14285714f;
        e->dz = z * (0.7f * rand_lfsr_unit() + 0.2f) * 0.14285714f;
        e->time *= 1.0f - 0.0000061037013f * R();
        e->spin *= 1.0f - rand_lfsr_unit() * 0.2f;
        n->life = t->life * rand() / 25206 + 4;
        e->at.z = -1.0f;
        }
    }
    g_task_current = t;
}

extern int g_task_paused;
extern Sprite *g_task_sq_ptr;
extern float math_hypot_2d(float, float), math_sin_angle16(int);
extern void task_destroy(Task *, int);

/* One ember: it falls, bounces off the rim, goes out in the water and draws itself with a trail. */
void fountain_spray_update(void)
{
    int turn;
    Sprite *p;
    Ember *e;
    Task *t = g_task_current;
    float y, dz, dx, d, k, z, size;
    Task *up = t->parent;
    Fire *fire = up->work;
    int zero = 0, two, n;
    Vec4 old;
    e = g_task_current_work;
    old = e->at;
    if (!g_task_paused) {
        if (!(t->life || t->unk_3C)) {
            old.z = 0.0f;
            task_destroy(t, 0);
            return;
        }
        t->x += e->dx;
        t->y += e->dy;
        t->z += e->dz;
        y = t->y;
        if (y < 3.5299998f && y > 3.4299996f) {
            dx = t->x - e->middle.x;
            dz = t->z - e->middle.z;
            d = math_hypot_2d(dx, dz);
            if (d < 2.3f) {
                t->y = 3.48f;
                e->dx = dx * (R() * 0.000009155553f + 0.3f) * 0.16666666f;
                e->dy = (rand_lfsr_unit() * 0.3f + 0.2f) * 0.2f;
                e->dz = dz * (rand_lfsr_unit() * 0.3f + 0.3f) * 0.16666666f;
                fountain_spray_split();
                e->time *= 1.1f - R() * 0.0000061037013f;
                e->spin *= 1.0f - rand_lfsr_unit() * 0.15f;
            }
        }
        if (y < -1.53f) {
            two = 2;
            old.z = 0.0f;
            if (!t->unk_3C) {
                t->unk_3C = 1;
                e->dx = 0.0f;
                e->dy = 0.0f;
                e->dz = 0.0f;
                e->phase = 0.0f;
                t->id = two;
            }
            n = 2;
            t->id = fire->away ? zero : n;
            e->phase += rand_lfsr_unit() * 0.325f + 0.35f;
            e->frame = (int)e->phase;
            if ((unsigned short)e->frame < 9) return;
            old.z = 0.0f;
            task_destroy(t, 0);
            return;
        }
        k = 0.9f;
        e->dx *= k;
        e->dz *= k;
        e->dy -= (k += rand_lfsr_unit() * 0.1f) * 0.0392f;
        if (e->dy < -0.17f) e->dy = -0.17f;
        if (fire->away) return;
        turn = t->unk_38;
        k = (math_sin_angle16(turn) + 1.0f) * 0.375f + 0.25f;
        t->unk_38 = (unsigned short)((rand() >> 1) + 0x1e61 + t->unk_38);
        e->color.part.r = (int)(e->size * k);
        e->color.part.g = (int)(e->rate * k);
        e->color.part.b = (int)(e->life * k);
        if (t->life > 8) e->color.part.a = (int)e->time;
        else e->color.part.a = (int)(e->time * math_sin_angle16(t->life << 11));
    } else if (t->unk_3C) return;
    ftrv(&t->x, (float *)&e->at);
    z = e->at.z;
    if (z > 0.0f) {
        float x, y;
        size = e->spin;
        z = 1.0f / z;
        e->at.z = z * g_stage_effect_depth.x;
        e->at.x = e->at.x * z + 320.0f;
        e->at.y = e->at.y * z + 240.0f;
        size *= z;
clamp:                                  /* makes SHC pick its scratch registers again */
        if (size < 0.68f) size = 0.68f;
        p = g_task_sq_ptr;
        ((Header *)p)->parameter = 0xa0840000;
        ((Header *)p)->isp = 0xcc000000;
        ((Header *)p)->tsp = 0x849180c0;
        ((Header *)p)->texture = zero;
        ((Header *)p)->offset = zero;
        ((Header *)p)->base = e->color.all;
        prefetch(p);
        p = (Sprite *)((char *)p + 32);
        p->z = p->bz = p->cz = e->at.z;
        p->parameter = 0xf0000000;
        x = e->at.x;
        y = e->at.y;
        p->x = p->cx = x;
        p->bx = x + size;
        p->dx = x - size;
        p->y = y - size;
        p->by = y;
        prefetch(p);
        p->cy = y + size;
        p->dy = y;
        prefetch((char *)p + 32);
        p++;
        if (!g_task_paused && old.z > 0.0f) {
            float at, wide, high, nx, ny;
            high = old.y - y;
            wide = old.x - x;
            for (at = 0.0f; at < 1.0f; at += 0.34f) {
                nx = at * wide + x;
                ny = y + at * high;
                p->x = p->cx = nx;
                p->bx = nx + size;
                p->dx = nx - size;
                p->y = ny - size;
                p->by = ny;
                prefetch(p);
                p->cy = ny + size;
                p->dy = ny;
                prefetch((char *)p + 32);
                p++;
                size *= 0.8f;
            }
        }
        g_task_sq_ptr = p;
    }
}
