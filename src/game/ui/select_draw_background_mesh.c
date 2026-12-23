/* @unit 8c0e5fa0-8c0e6660 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    float x, y, z, w;
    float sx, sy, sz;
    float u, v;
    unsigned int color;
} MeshVertex;

typedef struct {
    float rx, ry, rz;
    float tx, ty, tz;
    float shift;
    MeshVertex *v;
    float m[4][4];
} Mesh;

typedef struct {
    float x, y, z;
    float dx, dy, dz;
    float power;
    int unk_1C[6];
} Light;

typedef union {
    int color;
    unsigned char c[4];
} Color;

typedef struct {
    char unk_000[1988];
    Light lights[3];
} SelectScene;

extern SelectScene g_mode_work;
extern void math_mtx_rot_zyx_inverse(float (*)[4], float, float, float);

void select_transform_background_mesh(Mesh *mesh)
{
    Vec4 in;
    float p[4];
    Color c;
    unsigned int inf;
    float *pinf;
    MeshVertex *v = mesh->v;
    int i;
    unsigned int j;

    inf = 0x7F800000;
    pinf = (float *)&inf;

    math_mtx_rot_zyx_inverse(mesh->m, mesh->rx, mesh->ry, mesh->rz);
    mesh->m[3][0] = mesh->tx;
    mesh->m[3][1] = mesh->ty;
    mesh->m[3][2] = mesh->tz;
    ld_ext(mesh->m);
    in.w = 1.0f;
    for (i = 0; i < 1600; i++, v++) {
        ftrv((float *)v, p);
        if (p[2] > 0.0f) {
            float s, l;

            v->sz = 1.0f / p[2];
            s = v->sz * 756.0f;
            v->sx = s * p[0] + 320.0f;
            v->sy = s * p[1] + 240.0f;
            l = (p[2] + -300.0f) / 800.0f;
            for (j = 0; j < 3; j++) {
                Light *t = &g_mode_work.lights[j];
                float dx, dy, dz, d;
                int k;

                dx = (p[0] - t->x) * t->dx;
                dy = (p[1] - t->y) * t->dy;
                dz = (p[2] - t->z) * t->dz;
                d = dx * dx + dy * dy + dz * dz;
                l += t->power * 10000.0f / d;
                if (l > 1.0f) {
                    l = 1.0f;
                }
                if (l < 0.0f) {
                    l = 0.0f;
                }
                c.color = -1;
                k = l * 255.0f;
                c.c[2] = k;
                c.c[1] = k;
                c.c[0] = k;
                v->color = c.color;
            }
        } else {
            v->sz = *pinf;
            v->sx = *pinf;
            v->sy = *pinf;
        }
    }
}

typedef struct {
    unsigned int cmd;
    float x, y, z;
    float u, v;
    unsigned int color;
    unsigned int offset;
} TaVertex;

typedef struct {
    unsigned int addr : 26;
    unsigned int unk : 6;
} TaPos;

typedef struct {
    unsigned int word[8];
} TaHeader;

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    int unk_0C[4];
    unsigned int address;
    int unk_20[8];
} Tex;

typedef struct {
    TaVertex *q;
    unsigned int *pos;
    int unk_08;
} TaCursor;

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)

extern unsigned int *g_vertex_buffer_desc;
extern int g_select_background_texture_id;
extern Tex g_texture_table[];

#define VTX(q, p) \
    q->x = p->sx; q->y = p->sy; q->z = p->sz; \
    q->u = p->u + t; q->v = p->v + t; q->color = p->color; prefetch(q)

void select_draw_background_mesh(MeshVertex *m, float t)
{
    TaVertex *q;
    unsigned int *pos;
    int pad[1];
    TaVertex **pq = &q;
    unsigned int **pp = &pos;
    register unsigned int x;
    TaVertex *l, *h;
    MeshVertex *end;
    MeshVertex *a, *b;
    MeshVertex *n, *v;
    Tex *tex;
    int i, k;

    tex = &g_texture_table[g_select_background_texture_id];
    pos = g_vertex_buffer_desc;
    QACR0 = QACR1 = *pos >> 24;
    h = (TaVertex *)((*pos & 0x3FFFFFF) | 0xE0000000);
    ((TaHeader *)h)->word[0] = 0x808C000A;
    ((TaHeader *)h)->word[1] = 0xCB800000;
    ((TaHeader *)h)->word[2] = 0x2000206D;
    ((TaHeader *)h)->word[3] = ((tex->address >> 3) & 0x1FFFFF) | tex->format | 0x6600000;
    prefetch((void *)h);
    h++;
    q = h;
    v = n = m;
    n = n;                              /* dead statement: settles register order */
    end = m + 1560;
    n += 40;
    /* k is never read: the assignments to it only settle register order */
    k = end->color > 1600 ? 1 : 0;
    k = v->color > 0xE0000000 ? 1 : 0;
    for (; v < end; n += 40, v += 40) {
        k = v->color;
        a = v;
        b = n;
        q->cmd = (q + 1)->cmd = 0xE0000000;
        k = v->color;
        k = end->color;
        k = end->color;
        k = n->color;
        k = n->color;
        for (i = 0; i < 39; i++, a++, b++) {
            VTX(q, a);
            q++;
            VTX(q, b);
            q++;
        }
        VTX(q, a);
        q++;
        l = q;
        q->cmd = 0xF0000000;
        VTX(l, b);
        k = a->color;
        q++;
    }
    k = end->color > 1600 ? 1 : 0;
    k = v->color > 0xE0000000 ? 1 : 0;
    x = 0xFC000000;
    *pos = (x &= *pos) | ((unsigned int)q & 0x3FFFFFF);
}
