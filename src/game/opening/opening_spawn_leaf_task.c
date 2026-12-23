/* @unit 8c0df360-8c0df540 -round=zero -speed */
#include "game/opening_setup.h"

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char pad_0C[0x1C - 0x0C];
    unsigned int address;
    char pad_20[0x40 - 0x20];
} Texture;

typedef struct {
    float rot_x, rot_y, rot_z;
    short image;
    char kind;
    char tint;
    char points, own_uv, own_points, shade;
    unsigned int *head;
    int color;
    int offset_color;
    char pad_20[0x30 - 0x20];
    Vec4 vertices[4];
    char pad_70[8];
    unsigned int parameter;
    unsigned int isp;
    unsigned int tsp;
    unsigned int texture;
} FaceWork;

typedef struct {
    char pad_00[0x20];
    float x, y, z;
    char pos_w[0x40 - 0x2C];
    FaceWork w;
} FaceTask;

typedef struct {
    char pad_00[0x78];
    float phase;
} DustSeed;

extern Texture g_texture_table[];
extern char g_opening_leaf_task_name[];
extern float rand_lfsr_unit(void);
extern void opening_animate_leaf_task(void);

void opening_spawn_leaf_task(void)
{
    Vec4 v[4];
    Vec4 *z, *p, *b, *c, *d;
    FaceWork *w;
    SceneState *s;
    Task *t;
    Texture *tex;

    t = g_task_current;
    s = &g_opening_state;
    tex = &g_texture_table[s->tex[1]];
    z = v;
    if (0) /* SHC regalloc barrier */
        z++;
    if (0) /* SHC regalloc barrier */
        *(float *)t = -1.1f;
    p = z;
    p[0].x = -1.1f;
    p[0].y = -1.1f;
    b = p + 1;
    p[0].z = 0.0f;
    p[0].w = 0.0f;
    b = p + 1;
    if (0) { /* SHC regalloc barrier */
        b->x = 0;
        b->x = 0;
        b->x = 0;
    }
    b->x = 1.1f;
    b->y = -1.1f;
    b->z = 0.0f;
    b->w = 0.0f;
    c = p + 2;
    d = p + 3;
    if (0) /* SHC regalloc barrier */
        c->x = 0;
    c->x = -1.1f;
    c->y = 1.1f;
    c->z = 0.0f;
    c->w = 0.0f;
    d->x = 1.1f;
    d->y = 1.1f;
    d->z = 0.0f;
    d->w = 0.0f;
    if (t->frames == 0) {
        FaceTask *q;

        q = (FaceTask *)task_create(4, 1, opening_animate_leaf_task, g_opening_leaf_task_name);
        q->x = -0.5f;
        q->y = 2.0f;
        q->z = 0.0f;
        ((DustSeed *)v)->phase = rand_lfsr_unit() * 0.35f;
        if (0) { /* SHC regalloc barrier */
            q->x = 0;
            q->x = 0;
            q->x = 0;
            q->x = 0;
        }
        w = &q->w;
        w->image = 2;
        w->kind = 1;
        w->points = 4;
        w->own_uv = 0;
        w->own_points = 0;
        w->shade = 0;
        w->color = -1;
        w->offset_color = 0;
        w->vertices[0] = p[0];
        w->vertices[1] = *b;
        w->vertices[2] = *c;
        w->vertices[3] = *d;
        w->head = &w->parameter;
        w->parameter = 0x8280000A;
        w->isp = 0x88000000;
        w->tsp = 0x94B020ED;
        w->texture = (tex->address >> 3 & 0x1FFFFF) | tex->format | 0x02000000;
        w->rot_z = 0.0f;
        w->rot_y = 0.0f;
        w->rot_x = 0.0f;
    }
    t->frames++;
}
