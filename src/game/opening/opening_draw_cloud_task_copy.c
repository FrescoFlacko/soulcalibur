/* @unit 8c0d9da0-8c0da000 -round=zero -speed */
/* Opening: a second, identical copy of opening_draw_cloud_task. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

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

typedef struct {
    int unk_00[2];
    unsigned int address;
} Writer;

extern Writer *g_vertex_buffer_desc;
extern Texture g_texture_table[];
extern Mtx g_view_matrix;
extern void math_mtx_mul(Mtx *dst, Mtx *a, Mtx *b);
extern int render_project_to_screen(Vec4 *from, Vec4 *to);

/* Draws one cloud: a textured square, turned and moved by its task, and nearly transparent. The retail game has
 * this function twice; see opening_draw_cloud_task. */
void opening_draw_cloud_task_copy(void)
{
    Texture *texture;
    register unsigned int page;
    Vec4 *corner;
    SceneState *state;
    CloudWork *work;
    Mtx view_world;
    Vec4 out[4];
    unsigned int i;
    unsigned int *head;
    unsigned int *address;
    Mtx *world;
    Vertex *vertex;

    state = &g_opening_state;
    work = (CloudWork *)g_task_current_work;
    world = &work->m;
    math_mtx_rot_zyx(world, work->rot_x, work->rot_y, work->rot_z);
    world->m30 = work->x;
    world->m31 = work->y;
    world->m32 = work->z;
    math_mtx_mul(&view_world, &g_view_matrix, world);
    ld_ext(&view_world);
    for (i = 0; i < 4; i++)
        render_project_to_screen(&work->v[i], &out[i]);
    texture = &g_texture_table[state->tex[work->tex]];
    address = &g_vertex_buffer_desc->address;
    /* Write through the store queue at the end of the vertex buffer. */
    QACR0 = QACR1 = *address >> 24;
    head = (unsigned int *)((*address & QUEUE_OFFSET) | STORE_QUEUE);
    head[0] = 0x8080000A;
    head[1] = SC_ISP_DEPTH_GREATER;
    head[2] = 0x94B020DB;
    head[3] = ((texture->address >> 3) & SC_TCW_ADDRESS) | texture->format;
    prefetch(head);
    head += 8;
    /* The four corners. */
    vertex = (Vertex *)head;
    vertex[0].command = vertex[1].command = SC_TA_VERTEX;
    corner = &out[0];
    vertex->x = corner->x;
    vertex->y = corner->y;
    vertex->z = corner->z;
    vertex->u = 0.0f;
    vertex->v = 0.0f;
    vertex->color = 0x19FFFFFF;
    vertex->offset_color = 0x19FFFFFF;
    prefetch(vertex);
    vertex++;
    corner++;
    vertex->x = corner->x;
    vertex->y = corner->y;
    vertex->z = corner->z;
    vertex->u = 1.0f;
    vertex->v = 0.0f;
    vertex->color = 0x19FFFFFF;
    vertex->offset_color = 0x19FFFFFF;
    prefetch(vertex);
    vertex++;
    corner = &out[2];
    vertex->x = corner->x;
    vertex->y = corner->y;
    vertex->z = corner->z;
    vertex->u = 0.0f;
    vertex->v = 1.0f;
    vertex->color = 0x19FFFFFF;
    vertex->offset_color = 0x19FFFFFF;
    prefetch(vertex);
    vertex++;
    corner = &out[3];
    vertex->command = SC_TA_VERTEX_END;
    vertex->x = corner->x;
    vertex->y = corner->y;
    vertex->z = corner->z;
    vertex->u = 1.0f;
    vertex->v = 1.0f;
    vertex->color = 0x19FFFFFF;
    vertex->offset_color = 0x19FFFFFF;
    prefetch(vertex);

    page = QUEUE_AREA;
    page &= *address;
    page |= (unsigned int)(vertex + 1) & QUEUE_OFFSET;
    *address = page;
    if (0)
        debug_log_stub(0, texture); /* SHC regalloc barrier */
}
