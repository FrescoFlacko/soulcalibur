/* @unit 8c0da000-8c0da500 -round=zero -speed */
/* Opening: draws the ground that scrolls under a running fighter. */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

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
#define EMIT(q)                          \
    v->x = (q)->x;                       \
    v->y = (q)->y;                       \
    v->z = (q)->z;                       \
    v->u = (q)->u;                       \
    v->v = (q)->v + scroll;              \
    v->color = (q)->color;               \
    v->offset_color = (q)->offset_color; \
    prefetch(v);                         \
    v++;

#define EMITN(q)             \
    v->x = (q)->x;           \
    v->y = (q)->y;           \
    v->z = (q)->z;           \
    v->u = (q)->u;           \
    v->v = (q)->v + scroll;  \
    v->color = (q)->color;   \
    v->unk_1C = (q)->unk_04; \
    prefetch(v);

/* Draws the ground under a running fighter: a grid of 30 rows with 40 points, already projected, as one strip per
 * pair of rows. The texture scrolls with the speed of the fighter. It starts at frame 201 of the camera. */
void opening_draw_scrolling_ground(void)
{
    SceneState *state;
    Texture *texture;
    Vertex *v;
    unsigned int *address;
    int pad[1];
    GridPoint *upper, *lower, *near_row, *far_row, *end, *base;
    Vertex *last;
    GridWork *work;
    unsigned int page;
    float scroll;
    unsigned int *head;
    int i;

    state = &g_opening_state;
    work = *(GridWork **)((char *)state + 872);
    base = &work->points[0][0];
    texture = &g_texture_table[*(int *)((char *)state + 952)];
    if (*(int *)((char *)state + 832) >= 201) {
        work->scroll -= *(float *)((char *)state + 1168) / 100;
        scroll = work->scroll;
        if (scroll > 2.0f)
            scroll -= 2.0f;
        if (scroll < 0.0f)
            scroll += 2.0f;
        /* Write through the store queue at the end of the vertex buffer. */
        address = g_vertex_buffer_desc;
        QACR0 = QACR1 = *address >> 24;
        head = (unsigned int *)((*address & QUEUE_OFFSET) | STORE_QUEUE);
        head[0] = 0x8080008E;
        head[1] = SC_ISP_DEPTH_GREATER;
        head[2] = 0x207020ED;
        head[3] = ((texture->address >> 3) & SC_TCW_ADDRESS) | texture->format;
        prefetch(head);
        v = (Vertex *)(head + 8);
        near_row = far_row = base;
        end = &base[29 * 40];
        far_row += 40;
        for (; near_row < end; near_row += 40, far_row += 40) {
            v[0].command = v[1].command = SC_TA_VERTEX;
            lower = far_row;
            i = 0;
            upper = near_row;
            for (; i < 39; i++, upper++, lower++) {
                EMIT(upper) EMIT(lower)
            }
            EMIT(upper)(last = v)->command = SC_TA_VERTEX_END;
            if (0) /* SHC regalloc barrier */
                upper = near_row;
            last->x = lower->x;
            last->y = lower->y;
            last->z = lower->z;
            last->u = lower->u;
            last->v = lower->v + scroll;
            if (0) /* SHC regalloc barrier */
                v[0].command = 24;
            last->color = lower->color;
            if (0) /* SHC regalloc barrier */
                v[0].command = 29;
            last->offset_color = lower->offset_color;
            prefetch(last);
            v++;
            if (0) /* SHC regalloc barrier */
                near_row = upper;
            if (0) /* SHC regalloc barrier */
                end++;
        }
        if (0) /* SHC regalloc barrier */
            last->color = 0;
        if (0) /* SHC regalloc barrier */
            wind_init_from_vector(&v, &address, pad);
        if (0) /* SHC regalloc barrier */
            return;
        page = QUEUE_AREA;
        *address = (page & *address) | ((unsigned int)v & 0x3FFFFFF);
    }
}
