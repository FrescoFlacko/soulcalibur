/* @unit 8c0e5fa0-8c0e6660 -round=zero -speed */
/* Character select: the moving mesh in the background, lit by three lights. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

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

/* Turns, moves and projects the 40 by 40 vertices of the background mesh, and gives each a grey level from its
 * distance and from the three lights. A vertex behind the camera goes to infinity. */
void select_transform_background_mesh(Mesh *mesh)
{
    Vec4 in;
    float view[4];
    Color grey;
    unsigned int infinity_bits;
    float *infinity;
    MeshVertex *vertex = mesh->v;
    int i;
    unsigned int j;

    infinity_bits = 0x7F800000;
    infinity = (float *)&infinity_bits;

    math_mtx_rot_zyx_inverse(mesh->m, mesh->rx, mesh->ry, mesh->rz);
    mesh->m[3][0] = mesh->tx;
    mesh->m[3][1] = mesh->ty;
    mesh->m[3][2] = mesh->tz;
    ld_ext(mesh->m);
    in.w = 1.0f;
    for (i = 0; i < 1600; i++, vertex++) {
        ftrv((float *)vertex, view);
        if (view[2] > 0.0f) {
            float scale, light;

            vertex->sz = 1.0f / view[2];
            scale = vertex->sz * 756.0f;
            vertex->sx = scale * view[0] + 320.0f;
            vertex->sy = scale * view[1] + 240.0f;
            light = (view[2] + -300.0f) / 800.0f;
            for (j = 0; j < 3; j++) {
                Light *lamp = &g_mode_work.lights[j];
                float dx, dy, dz, dist_sq;
                int level;

                dx = (view[0] - lamp->x) * lamp->dx;
                dy = (view[1] - lamp->y) * lamp->dy;
                dz = (view[2] - lamp->z) * lamp->dz;
                dist_sq = dx * dx + dy * dy + dz * dz;
                light += lamp->power * 10000.0f / dist_sq;
                if (light > 1.0f) {
                    light = 1.0f;
                }
                if (light < 0.0f) {
                    light = 0.0f;
                }
                grey.color = -1;
                level = light * SC_COLOR_MAX_F;
                grey.c[2] = level;
                grey.c[1] = level;
                grey.c[0] = level;
                vertex->color = grey.color;
            }
        } else {
            vertex->sz = *infinity;
            vertex->sx = *infinity;
            vertex->sy = *infinity;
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

#define VTX(q, p)        \
    q->x = p->sx;        \
    q->y = p->sy;        \
    q->z = p->sz;        \
    q->u = p->u + t;     \
    q->v = p->v + t;     \
    q->color = p->color; \
    prefetch(q)

/* Draws the background mesh as 39 textured strips of 80 vertices, each between two rows of the mesh. t is not
 * used. */
void select_draw_background_mesh(MeshVertex *mesh, float t)
{
    TaVertex *vertex;
    unsigned int *write_place;
    int pad[1];
    TaVertex **vertex_link = &vertex;
    unsigned int **place_link = &write_place;
    register unsigned int x;
    TaVertex *last, *queue;
    MeshVertex *end;
    MeshVertex *upper, *lower;
    MeshVertex *next_row, *row;
    Tex *texture;
    int i, k;

    texture = &g_texture_table[g_select_background_texture_id];
    write_place = g_vertex_buffer_desc;
    QACR0 = QACR1 = *write_place >> 24;
    queue = (TaVertex *)((*write_place & QUEUE_OFFSET) | STORE_QUEUE);
    /* The polygon header, written through the store queue. */
    ((TaHeader *)queue)->word[0] = 0x808C000A;
    ((TaHeader *)queue)->word[1] = 0xCB800000;
    ((TaHeader *)queue)->word[2] = 0x2000206D;
    ((TaHeader *)queue)->word[3] =
        ((texture->address >> 3) & SC_TCW_ADDRESS) | texture->format | 0x6600000;
    prefetch((void *)queue);
    queue++;
    vertex = queue;
    row = next_row = mesh;
    next_row = next_row; /* SHC regalloc barrier */
    end = mesh + 1560;
    next_row += 40;
    /* k is never read: the assignments to it only settle register order */
    k = end->color > 1600 ? 1 : 0;
    k = row->color > 0xE0000000 ? 1 : 0;
    for (; row < end; next_row += 40, row += 40) {
        k = row->color;
        upper = row;
        lower = next_row;
        vertex->cmd = (vertex + 1)->cmd = SC_TA_VERTEX;
        k = row->color;
        k = end->color;
        k = end->color;
        k = next_row->color;
        k = next_row->color;
        for (i = 0; i < 39; i++, upper++, lower++) {
            VTX(vertex, upper);
            vertex++;
            VTX(vertex, lower);
            vertex++;
        }
        VTX(vertex, upper);
        vertex++;
        last = vertex;
        vertex->cmd = SC_TA_VERTEX_END;
        VTX(last, lower);
        k = upper->color;
        vertex++;
    }
    k = end->color > 1600 ? 1 : 0;
    k = row->color > 0xE0000000 ? 1 : 0;
    x = QUEUE_AREA;
    *write_place = (x &= *write_place) | ((unsigned int)vertex & QUEUE_OFFSET);
}
