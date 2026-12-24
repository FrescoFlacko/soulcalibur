/* @unit 8c0b1820-8c0b2000 -round=zero -speed */
/* Moves and draws a halo; also starts the flames on the limbs. */
#include <machine.h>
#include "game/sc_ui_defs.h"

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    float m[3][4];
    Vec4 place;
} Mtx;

typedef struct {
    char unk_0000[0x5C0C];
    int side; /* 0x5C0C */
    char unk_5C10[0x5D40 - 0x5C10];
    int style; /* 0x5D40 */
} Fighter;

/* A ring that grows from a hit. */
typedef struct {
    Fighter *fighter; /* 0x00 */
    int time; /* 0x04 */
    int kind; /* 0x08 */
    int unk_0C[4];
    Mtx matrix; /* 0x1C */
    int gray; /* 0x5C */
    int gray_step;
    int back; /* 0x64 */
} Ring;

typedef struct {
    float m00, m01, m02, m03, m10, m11, m12, m13, m20, m21, m22, m23, m30, m31, m32, m33;
} Light;

/* The same on the ground, with the matrix that casts its light. */
typedef struct {
    Fighter *fighter; /* 0x00 */
    int time; /* 0x04 */
    int kind; /* 0x08 */
    int unk_0C[4];
    Mtx matrix; /* 0x1C */
    Light light; /* 0x5C */
    int gray; /* 0x9C */
    int gray_step;
    int back; /* 0xA4 */
} Halo;

typedef struct {
    unsigned int v;
} Uv;

/* A strip vertex as the graphics chip reads it, with 16-bit texture coordinates. */
typedef struct {
    unsigned int parameter;
    float x, y, z;
    Uv uv; /* 0x10 */
    int unk_14;
    unsigned int color; /* 0x18 */
    unsigned int offset;
} Vertex;

typedef struct {
    unsigned int parameter, mode, tsp, texture;
    int unk_10[4];
} Header;

typedef struct {
    unsigned char texture, palette;
    Uv uv0, uv1, uv2, uv3; /* 0x04 */
} Image;

typedef struct {
    int unk_00[7];
    unsigned int address; /* 0x1C */
    int unk_20[2];
} Texture;

typedef struct {
    char unk_00[0x10];
    float unk_10; /* 0x10 */
    int unk_14;
    float unk_18, unk_1C; /* 0x18 */
    char unk_20[0x6F4 - 0x20];
    unsigned int *list; /* 0x6F4 */
} Graphics;

typedef struct {
    char unk_000[0xC4];
    int side; /* 0x0C4 */
    char unk_0C8[0x460 - 0xC8];
    int split; /* 0x460 */
} System;

#define GRAY(x)                                                                      \
    ((unsigned char)(x) << 24 | (unsigned char)(x) << 16 | (unsigned char)(x) << 8 | \
     (unsigned char)(x))

extern Vec4 g_effect_points[];
extern Vec4 g_effect_ring_shapes[][32];
extern Mtx g_view_matrix, g_effect_scratch_matrix;
extern Image g_ring_images_2p[], g_ring_images_1p[];
extern int g_effect_frame_count, g_system_paused, g_system_game_frame;
extern Texture g_effect_textures[];
extern System g_system;
extern unsigned int *g_vertex_buffer_desc;
extern void *effect_alloc(int kind);
extern void math_mtx_copy_rot(float *out, void *in);
extern void math_project_points(void *source, Vec4 *points, int count);
void effect_draw_halo_fan(Vec4 *points, Image *image, unsigned int color, int phase, Halo *halo);

/* One frame of a halo; -1 when it is over. */
int effect_update_halo(Halo *halo)
{
    register int shape;
    register unsigned int color;
    register Vec4 *points;
    register Mtx *view;
    Mtx *matrix;
    register Image *image;
    register int phase;
    register int gray;

    matrix = &halo->matrix;
    points = g_effect_points;
    view = &g_effect_scratch_matrix;
    ld_ext((void *)&g_view_matrix);
    ftrv(matrix->m[3], view->m[3]);
    math_mtx_copy_rot((float *)view, &halo->light);
    ld_ext((void *)view);
    math_project_points(g_effect_ring_shapes, points, 1);
    if (halo->back == 0)
        shape = 8 - halo->time / 2;
    else
        shape = halo->time / 2;
    math_project_points(g_effect_ring_shapes[shape], points + 1, 32);
    gray = halo->gray >> 12;
    color = GRAY(gray);
    if (halo->fighter->side)
        image = g_ring_images_2p;
    else
        image = g_ring_images_1p;
    gray = g_effect_frame_count;
    if (g_system_game_frame & 1)
        phase = 0xAAAAAAAA;
    else
        phase = 0x55555555;
    phase &= gray;
    effect_draw_halo_fan(points, image, color, phase, halo);
    if (!g_system_paused) {
        halo->time--;
        halo->gray -= halo->gray_step;
    }
    if (halo->time == 0)
        return -1;
    return 0;
}

/* Draw the slices of the fan whose bit is set in `mask`. */
void effect_draw_halo_fan(register Vec4 *points, register Image *image, unsigned int color,
                          register int mask, Halo *halo)
{
    Image *part;
    register Vertex *vertex;
    register unsigned int *list;
    register Header *header;
    register Vec4 *centre;
    register Vec4 *rim;
    Vec4 *first;
    register Texture *texture;
    register int i;
    Vertex *next;

    list = g_vertex_buffer_desc + SC_LIST_TRANSLUCENT;
    QACR0 = (QACR1 = *list >> 24);
    header = (Header *)((*list & QUEUE_OFFSET) | STORE_QUEUE);
    header->parameter = 0x8080000B;
    header->mode = 0x8EC00000;
    header->tsp = 0x8491A0ED;
    texture = &g_effect_textures[image->texture];
    header->texture =
        ((texture->address >> 3) & SC_TCW_ADDRESS) | (image->palette << 21) | SC_TCW_PALETTE_4BIT;
    prefetch(header);
    header++;
    vertex = (Vertex *)header;
    centre = points;
    first = centre;
    first++;
    rim = first;
    next = vertex + 1;
    i = 31;
    vertex->offset = (next = vertex + 1)->offset = 0;
    vertex->color = next->color = color;
    for (; i >= 0; i--) {
        if (mask & 1) {
            part = &image[mask & 3];
            vertex->parameter = (next = vertex + 1)->parameter = SC_TA_VERTEX;
            vertex->x = next->x = centre->x;
            vertex->y = next->y = centre->y;
            vertex->z = next->z = centre->w;
            vertex->uv = part->uv0;
            prefetch(vertex);
            vertex++;
            vertex->uv = part->uv1;
            prefetch(vertex);
            vertex++;
            vertex->x = rim->x;
            vertex->y = rim->y;
            vertex->z = rim->w;
            vertex->uv = part->uv2;
            prefetch(vertex);
            vertex++;
            if (i == 0)
                rim = first;
            else
                rim++;
            vertex->parameter = SC_TA_VERTEX_END;
            vertex->x = rim->x;
            vertex->y = rim->y;
            vertex->z = rim->w;
            vertex->uv = part->uv3;
            prefetch(vertex);
            vertex++;
        } else
            rim++;
        mask >>= 1;
    }
    if (!g_system.split || (((int *)halo)[-2] & 1) == g_system.side) {
        unsigned int word;

        word = QUEUE_AREA;
        word &= *list;
        word |= (unsigned int)vertex & QUEUE_OFFSET;
        *list = word;
    }
}

typedef struct Node {
    struct Node *prev, *next;
    int unk_08[4];
} Node; /* 0x18 bytes */

typedef struct {
    Node *free;
    Node *used;
    Node *tail;
    Node node[64];
    char *fighter; /* 0x60C */
    int time; /* 0x610 */
    int active;
    int parts; /* 0x618 */
    int part;
    int style;
    int palette;
    int steady;
} Effect;

extern unsigned short g_effect_palette_table[];
extern int g_effect_quiet_start;

/* Starts flames along the limbs of a fighter. packed is the same as for effect_start_body_flames, only the groups
 * differ, and Ivy's weapon counts as one long limb. */
void effect_start_limb_flames(char *fighter, int packed)
{
    register Effect *effect;
    register int flags;
    int one;
    register int mask;
    register int part;
    register Node *node;
    register Node *last;
    register int i;

    effect = effect_alloc(9);
    if (effect) {
        packed = (unsigned short)packed;
        flags = packed;
        effect->fighter = fighter;
        effect->part = 2;
        one = 1;
        /* A group of parts, or the limb that the part belongs to. */
        if (flags & 0x8000) {
            part = flags & 31;
            if (part == 19)
                part = 0x9911;
            else if (part == 20)
                part = 0x36220;
            else if (part == 0)
                part = 1909;
            else if (part == 11)
                part = 0x3F800;
            else {
                part = one << part;
                if (part & 0x70)
                    part = 0x70;
                else if (part & 0x700)
                    part = 0x700;
                else if (part & 0x7000)
                    part = 0x7000;
                else if (part & 0x38000)
                    part = 0x38000;
                else if (part & 0x2FE00000) {
                    if (((Fighter *)fighter)->style == SC_CHAR_IVY)
                        part = 0x1FE00000;
                }
            }
            effect->parts = part;
        } else
            effect->parts = one << (flags & 31);
        effect->time = 30;
        /* Go to the first part of the set. */
        while (!(effect->parts & one)) {
            effect->parts >>= 1;
            effect->part++;
            effect->time--;
        }
        if (!g_effect_quiet_start)
            effect->steady = 0;
        else
            effect->steady = one;
        mask = 15;
        effect->style = (flags >> 9) & mask;
        part = mask & (flags >> 5);
        if (part == 14)
            effect->palette = -1;
        else
            effect->palette = g_effect_palette_table[part];
        effect->active = 0;
        /* All nodes are free. */
        node = effect->node;
        effect->free = node;
        effect->used = 0;
        last = 0;
        for (i = 0; i < 63; i++) {
            node->prev = last;
            node->next = node + 1;
            last = node;
            node++;
        }
        effect->tail = node;
        node->prev = last;
        node->next = 0;
    }
}
