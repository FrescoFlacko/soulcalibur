/* @unit 8c0da000-8c0da500 -round=zero -speed */
#include "game/opening_setup.h"

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char pad_0C[0x1C - 0x0C];
    unsigned int address;
    char pad_20[0x20];
} Texture;

typedef struct {
    unsigned int command;
    float x, y, z, u, v;
    unsigned int color;
    unsigned int offset_color;
} Vertex;

typedef struct {
    unsigned int color;
    unsigned int offset_color;
    char pad_08[0x18 - 0x08];
    float x, y, z;
    char pad_24[4];
    float u, v;
} GridPoint;

typedef struct {
    char pad_00[0x58];
    float scroll;
    char pad_5C[4];
    GridPoint points[31][40];
} GridWork;
extern unsigned int *g_vertex_buffer_desc;
extern Texture g_texture_table[];
#define EMIT(q) \
    v->x = (q)->x; \
    v->y = (q)->y; \
    v->z = (q)->z; \
    v->u = (q)->u; \
    v->v = (q)->v + scroll; \
    v->color = (q)->color; \
    v->offset_color = (q)->offset_color; \
    prefetch(v); \
    v++;

#define EMITN(q) \
    v->x = (q)->x; \
    v->y = (q)->y; \
    v->z = (q)->z; \
    v->u = (q)->u; \
    v->v = (q)->v + scroll; \
    v->color = (q)->color; \
    v->unk_1C = (q)->unk_04; \
    prefetch(v);

void opening_draw_scrolling_ground(void)
{
    SceneState *s;
    Texture *tex;
    Vertex *v;
    unsigned int *address;
    int pad[1];
    GridPoint *a, *b, *p, *q, *end, *base;
    Vertex *last;
    GridWork *w;
    unsigned int page;
    float scroll;
    unsigned int *head;
    int i;

    s = &g_opening_state;
    w = *(GridWork **)((char *)s + 872);
    base = &w->points[0][0];
    tex = &g_texture_table[*(int *)((char *)s + 952)];
    if (*(int *)((char *)s + 832) >= 201) {
        w->scroll -= *(float *)((char *)s + 1168) / 100;
        scroll = w->scroll;
        if (scroll > 2.0f)
            scroll -= 2.0f;
        if (scroll < 0.0f)
            scroll += 2.0f;
        address = g_vertex_buffer_desc;
        *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C = *address >> 24;
        head = (unsigned int *)((*address & 0x3FFFFFF) | 0xE0000000);
        head[0] = 0x8080008E;
        head[1] = 0x88000000;
        head[2] = 0x207020ED;
        head[3] = ((tex->address >> 3) & 0x1FFFFF) | tex->format;
        prefetch(head);
        v = (Vertex *)(head + 8);
        p = q = base;
        end = &base[29 * 40];
        q += 40;
        for (; p < end; p += 40, q += 40) {
            v[0].command = v[1].command = 0xE0000000;
            b = q;
            i = 0;
            a = p;
            for (; i < 39; i++, a++, b++) {
                EMIT(a) EMIT(b) } EMIT(a) (last = v)->command = 0xF0000000;
                if (0) /* SHC regalloc barrier */
                    a = p;
                last->x = b->x;
                last->y = b->y;
                last->z = b->z;
                last->u = b->u;
                last->v = b->v + scroll;
                if (0) /* SHC regalloc barrier */
                    v[0].command = 24;
                last->color = b->color;
                if (0) /* SHC regalloc barrier */
                    v[0].command = 29;
                last->offset_color = b->offset_color;
                prefetch(last);
                v++;
                if (0) /* SHC regalloc barrier */
                    p = a;
                if (0) /* SHC regalloc barrier */
                    end++;
            }
            if (0) /* SHC regalloc barrier */
                last->color = 0;
            if (0) /* SHC regalloc barrier */
                wind_init_from_vector(&v, &address, pad);
            if (0) /* SHC regalloc barrier */
                return;
            page = 0xFC000000;
            *address = (page & *address) | ((unsigned int)v & 0x3FFFFFF);
        }
}
