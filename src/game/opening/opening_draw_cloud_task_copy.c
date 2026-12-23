/* @unit 8c0d9da0-8c0da000 -round=zero -speed */
#include "game/opening_setup.h"

typedef struct {
    Vec4 v[4];
    Mtx m;
    float x, y, z;
    float rot_x, rot_y, rot_z;
    int tex;
} CloudWork;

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

typedef struct { int unk_00[2]; unsigned int address; } Writer;

extern Writer *g_vertex_buffer_desc;
extern Texture g_texture_table[];
extern Mtx g_view_matrix;
extern void math_mtx_mul(Mtx *dst, Mtx *a, Mtx *b);
extern int render_project_to_screen(Vec4 *from, Vec4 *to);

void opening_draw_cloud_task_copy(void)
{
    Texture *tex;
    register unsigned int page;
    Vec4 *p;
    SceneState *s;
    CloudWork *w;
    Mtx mtx;
    Vec4 out[4];
    unsigned int i;
    unsigned int *head;
    unsigned int *address;
    Mtx *m;
    Vertex *v;

    s = &g_opening_state;
    w = (CloudWork *)g_task_current_work;
    m = &w->m;
    math_mtx_rot_zyx(m, w->rot_x, w->rot_y, w->rot_z);
    m->m30 = w->x;
    m->m31 = w->y;
    m->m32 = w->z;
    math_mtx_mul(&mtx, &g_view_matrix, m);
    ld_ext(&mtx);
    for (i = 0; i < 4; i++)
        render_project_to_screen(&w->v[i], &out[i]);
    tex = &g_texture_table[s->tex[w->tex]];
    address = &g_vertex_buffer_desc->address;
    *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C = *address >> 24;
    head = (unsigned int *)((*address & 0x3FFFFFF) | 0xE0000000);
    head[0] = 0x8080000A;
    head[1] = 0x88000000;
    head[2] = 0x94B020DB;
    head[3] = ((tex->address >> 3) & 0x1FFFFF) | tex->format;
    prefetch(head);
    head += 8;
    v = (Vertex *)head;
    v[0].command = v[1].command = 0xE0000000;
    p = &out[0];
    v->x = p->x;
    v->y = p->y;
    v->z = p->z;
    v->u = 0.0f;
    v->v = 0.0f;
    v->color = 0x19FFFFFF;
    v->offset_color = 0x19FFFFFF;
    prefetch(v);
    v++;
    p++;
    v->x = p->x;
    v->y = p->y;
    v->z = p->z;
    v->u = 1.0f;
    v->v = 0.0f;
    v->color = 0x19FFFFFF;
    v->offset_color = 0x19FFFFFF;
    prefetch(v);
    v++;
    p = &out[2];
    v->x = p->x;
    v->y = p->y;
    v->z = p->z;
    v->u = 0.0f;
    v->v = 1.0f;
    v->color = 0x19FFFFFF;
    v->offset_color = 0x19FFFFFF;
    prefetch(v);
    v++;
    p = &out[3];
    v->command = 0xF0000000;
    v->x = p->x;
    v->y = p->y;
    v->z = p->z;
    v->u = 1.0f;
    v->v = 1.0f;
    v->color = 0x19FFFFFF;
    v->offset_color = 0x19FFFFFF;
    prefetch(v);
    
    page = 0xFC000000;
    page &= *address;
    page |= (unsigned int)(v + 1) & 0x3FFFFFF;
    *address = page;
    if (0) debug_log_stub(0, tex); /* SHC regalloc barrier */
}
