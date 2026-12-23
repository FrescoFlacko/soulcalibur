/* @unit 8c07ff40-8c080340 -round=zero -speed */
#include "game/sh4_math.h"

typedef struct {
    int unk_00[2];
    float heat;                         /* 0x08 */
    int unk_0C[6];
    int image;                          /* 0x24 */
    char part[15];                      /* 0x28 */
    unsigned char shade;                /* 0x37 */
    short unk_38, frame;                /* 0x38 */
    int unk_3C[5];
    unsigned int flags;                 /* 0x50 */
    char unk_54[3];
    unsigned char colour[4], offset[4]; /* 0x57 */
    char unk_5F[25];
    float tint[3];                      /* 0x78 */
    float bright;                       /* 0x84 */
    int unk_88[4];
    float angle;                        /* 0x98 */
    int unk_9C[3];
    int hidden;                         /* 0xA8 */
} Fire;
typedef struct {
    int kind;
    float size, rate, life;             /* 0x04 */
    int unk_10[2];
    float unk_18;                       /* 0x18 */
    int unk_1C;
    float sx, sy, stretch_x, stretch_y, depth_scale;       /* 0x20 */
    unsigned char ta_list, reload_view, on_ground, flip;
    short wide_uvs, frame;
    char *part;                         /* 0x3C */
    int image;                          /* 0x40 */
    float spin;                         /* 0x44 */
    float dx, dy, dz;                   /* 0x48 */
    int unk_54;
    Vec3 from;                          /* 0x58 */
    int unk_64[2];
    float time;                         /* 0x6C */
} Ember;
typedef struct Task {
    struct Task *next, *prev, *parent;
    short children, depth;              /* 0x0C */
    short id, life;                     /* 0x10 */
    int unk_14;
    void (*run)(void);
    int unk_1C;
    float x, y, z, w;
    int unk_30, unk_34, unk_38, unk_3C;
} Task;
extern Task *g_task_current;
extern void *g_task_current_work;
extern char k_task_name_fountain_spray[];
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern void fountain_spray_update(void);
extern float math_sin_turns(float), math_get_last_cos(void), rand_lfsr_unit(void);
extern int rand(void), syTmrGenGetCount(void);
#define R() (rand() & 0x7fff)

/* The fire's outer glow: takes its colour from the parent and now and then throws off an ember. */
void fountain_top_glow_update(void)
{
    Task *t = g_task_current, *n; Fire *f = (Fire *)g_task_current_work, *from;
    Ember *e;
    float s, c, k, v, bright;
    float *tint;
    unsigned char *low, *high;
    int i;

    from = (Fire *)(t->parent + 1);
    f->hidden = from->hidden;
    if (from->hidden) {
        t->id = 0;
        f->heat = -1.0f;
        goto after;
    }
    t->id = 1;
    f->frame = from->frame;
    f->shade = from->shade;
    if (f->heat > 0.065f)
        f->flags |= 0x2000;
    else
        f->flags = f->flags & 0xffff9fff;
    bright = from->bright;
    tint = f->tint;
    low = &f->colour[3];
    high = &f->offset[3];
    if (0) f->heat = *tint; /* SHC regalloc barrier */
    if (0) f->shade = *high;
    for (i = 3; i; tint++, low--, high--, i--) {
        v = *tint * bright;
        if (v > 255.0f) {
            *low = 255;
            *high = (int)(v - 255.0f);
            continue;
        }
        *low = (int)v;
        *high = 0;
    }
after:
    if (rand() >= 3276 && !(f->heat > 0.0f))
        return;
    n = task_create(7, 1, fountain_spray_update, k_task_name_fountain_spray);
    if (!n)
        return;
    e = (Ember *)(n + 1);
    e->kind = 2;
    s = math_sin_turns(R() * 0.000018311105f + f->angle);
    c = math_get_last_cos();
    n->w = 1.0f;
    if (R() * 0.00003051851f > 0.7f) {
        k = rand_lfsr_unit() * 0.6f + 0.4f;
        s *= k;
        c = c * k;
        n->x = t->x + s;
        n->z = t->z + c;
        k = rand_lfsr_unit() * 0.5f; n->y = t->y + k + 1.5f;
        e->dy = (rand_lfsr_unit() * 0.65f + 0.3f) * 0.16666666f;
    } else {
        k = rand_lfsr_unit() * 0.2f + 0.8f;
        s *= k; c = c * k;
        n->x = t->x + s * 4.5f;
        n->z = t->z + c * 4.5f;
        n->y = -0.83f;
        e->dy = -0.17f;
    }
    e->dx = s * (R() * 0.000021362956f + 0.2f) * 0.16666666f;
    e->dz = c * (rand_lfsr_unit() * 0.7f + 0.2f) * 0.16666666f;
    e->from.x = t->x;
    e->from.z = t->z;
    e->from.y = 0.0f;
    e->unk_18 = -1.0f;
    e->spin = (R() * 0.0000012207403f + 0.04f) * 615.0f;
    e->size = (R() * 0.0000076296274f + 0.75f) * 200.0f;
    e->rate = (rand_lfsr_unit() * 0.2f + 0.8f) * 240.0f;
    e->life = (rand_lfsr_unit() * 0.25f + 0.75f) * 255.0f;
    e->time = (R() * 0.0000091555528f + 0.7f) * 150.0f;
    n->life = (rand() >> 7) + 16;
    e->sx = e->sy = 92.249993f;
    e->depth_scale = e->stretch_x = e->stretch_y = 1.0f;
    e->ta_list = 2;
    e->reload_view = 0;
    e->on_ground = 1;
    e->flip = syTmrGenGetCount() & 1;
    e->frame = 0;
    from = (Fire *)(t->parent->parent + 1);
    e->part = from->part;
    e->image = from->image;
}
