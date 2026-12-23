/* @unit 8c0db460-8c0db600 -round=zero -speed */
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
    unsigned int offset_color : 32;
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
extern char g_opening_nightmare_glow_task_name[];
extern float rand_lfsr_unit(void);
extern void opening_animate_nightmare_glow_task(void);

void opening_create_nightmare_glow(void)
{
    Vec4 v[4];
    Vec4 *z;
    Vec4 *p;
    Vec4 *b;
    Vec4 *c;
    Vec4 *d;
    FaceWork *w;
    SceneState *s;
    Texture *tex;
    FaceTask *q;

    s = &g_opening_state;
    tex = &g_texture_table[s->tex[0]];
    if (0) /* SHC regalloc barrier */
        *(float *)s = -4.5f;
    z = v;
    if (0) /* SHC regalloc barrier */
        z++;
    p = z;
    p[0].x = -4.5f;
    p[0].y = -4.5f;
    p[0].z = -8.0f;
    p[0].w = 0.0f;
    b = p + 1;
    if (0) { /* SHC regalloc barrier */
        b->x = 0;
        b->x = 0;
        b->x = 0;
        b->x = 0;
    }
    b->x = 4.5f;
    b->y = -4.5f;
    b->z = -8.0f;
    b->w = 0.0f;
    c = p + 2;
    c->x = -4.5f;
    c->y = 4.5f;
    c->z = -8.0f;
    c->w = 0.0f;
    d = p + 3;
    if (0) { /* SHC regalloc barrier */
        d->x = -8.0f;
        d->x = -8.0f;
        d->x = -8.0f;
        d->x = -8.0f;
    }
    d->x = 4.5f;
    d->y = 4.5f;
    d->z = -8.0f;
    d->w = 0.0f;
    if (0) /* SHC regalloc barrier */
        rand_lfsr_unit();
    q = (FaceTask *)task_create(4, 1, opening_animate_nightmare_glow_task, g_opening_nightmare_glow_task_name);
    q->x = -3.0f;
    q->y = -3.0f;
    q->z = -8.0f;
    ((DustSeed *)v)->phase = rand_lfsr_unit() * 0.35f;
    if (0) { /* SHC regalloc barrier */
        q->x = -8.0f;
        q->x = -8.0f;
        q->x = -8.0f;
    }
    if (0) { /* SHC regalloc barrier */
        q->x = -8.0f;
        q->x = -8.0f;
        q->x = -8.0f;
    }
    w = &q->w;
    w->image = 0;
    w->kind = 1;
    w->points = 4;
    w->own_uv = 0;
    w->own_points = 0;
    w->shade = 0;
    w->offset_color = 0;
    w->vertices[0] = p[0];
    w->vertices[1] = *b;
    w->vertices[2] = *c;
    w->vertices[3] = *d;
    w->head = &w->parameter;
    w->parameter = 0x8080008B;
    w->isp = 0x88000000;
    w->tsp = 0x20B020ED;
    w->texture = (tex->address >> 3 & 0x1FFFFF) | tex->format;
    w->rot_z = 0.0f;
    w->rot_y = 0.0f;
    w->rot_x = 0.0f;
}
