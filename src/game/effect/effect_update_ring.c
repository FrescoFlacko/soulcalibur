/* @unit 8c0b1140-8c0b1820 -round=zero -speed */
#include "game/sc_ui_defs.h"
/* Moves and draws the ring of a hit; also starts a halo. */
#include <machine.h>

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    char zz;
} Zz;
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
    float view_scale; /* 0x10 */
    int unk_14;
    float screen_scale_x, screen_scale_y; /* 0x18 */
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
extern int g_effect_frame_count, g_system_paused;
extern Texture g_effect_textures[];
extern System g_system;
extern Graphics g_render_state;
extern unsigned int *g_vertex_buffer_desc;
extern Vec4 g_effect_scratch_vec;
extern void *effect_alloc(int kind);
extern void math_mtx_mul(Mtx *out, Mtx *a, Mtx *b);
extern void math_mtx_rot_zyx(Mtx *matrix, float x, float y, float z);
extern void math_mtx_copy_rot(Light *out, Mtx *in);
extern void math_matrix_scale_axes(Mtx *matrix, Vec4 *scale);
extern void math_project_points(void *source, Vec4 *points, int count);

void effect_draw_ring_band(Vec4 *points, Image *image, int palette, unsigned int color, int phase,
                           Ring *ring);

/* One frame of a ring; -1 when it is over. */
int effect_update_ring(Ring *ring)
{
    register int shape;
    register Image *image;
    register Vec4 *points;
    register int gray;
    register int palette;
    register Mtx *view;
    int phase;
    register unsigned int color;

    points = g_effect_points;
    if (ring->back == 0)
        shape = 8 - ring->time / 2;
    else
        shape = (ring->time - 1) / 2;
    view = &g_effect_scratch_matrix;
    math_mtx_mul(view, &g_view_matrix, &ring->matrix);
    ld_ext((void *)view);
    ((Zz *)shape)->zz;
    math_project_points(g_effect_ring_shapes[shape], points, 64);
    gray = ring->gray >> 12;
    color = GRAY(gray);
    if (ring->fighter->side)
        image = g_ring_images_2p;
    else
        image = g_ring_images_1p;
    if (ring->kind == 0)
        palette = 45;
    else
        palette = -1;
    effect_draw_ring_band(points, image, palette, color, g_effect_frame_count, ring);
    if (!g_system_paused) {
        ring->time--;
        ring->gray += ring->gray_step;
    }
    if (ring->time == 0)
        return -1;
    return 0;
}

/* Draw the band between two rows of 32 points. */
void effect_draw_ring_band(register Vec4 *points, register Image *image, int palette,
                           register unsigned int color, int phase, Ring *ring)
{
    unsigned int *list;
    register Header *header;
    Vertex *vertex;
    Vertex *next;
    register Vec4 *inner;
    register Vec4 *outer;
    Vec4 *second;
    register Texture *texture;
    System *system;
    register int i;

    list = g_vertex_buffer_desc + SC_LIST_TRANSLUCENT;
    QACR0 = (QACR1 = *list >> 24);
    header = (Header *)((*list & QUEUE_OFFSET) | STORE_QUEUE);
    if (palette == -1)
        palette = image->palette;
    header->parameter = 0x8080000B;
    header->mode = 0x8EC00000;
    header->tsp = 0x8491A0ED;
    texture = &g_effect_textures[image->texture];
    header->texture =
        ((texture->address >> 3) & SC_TCW_ADDRESS) | (palette << 21) | SC_TCW_PALETTE_4BIT;
    prefetch(header);
    header++;
    vertex = (Vertex *)header;
    outer = second = points + 32;
    i = 32;
    phase &= 3;
    inner = points;
    vertex->parameter = (next = vertex + 1)->parameter = SC_TA_VERTEX;
    vertex->x = inner->x;
    vertex->y = inner->y;
    vertex->z = inner->w;
    if ((char)(i & 1))
        vertex->uv = image[phase].uv0;
    else
        vertex->uv = image[phase].uv1;
    vertex->color = color;
    vertex->offset = next->offset = 0;
    prefetch(vertex);
    vertex++;
    inner->x;
    while (i > 0) {
        vertex->x = outer->x;
        vertex->y = outer->y;
        vertex->z = outer->w;
        if (i & 1) {
            vertex->uv = image[phase].uv2;
            phase = 3 & (phase + 1);
        } else
            vertex->uv = image[phase].uv3;
        vertex->color = color;
        prefetch(vertex);
        vertex++;
        inner++;
        outer++;
        i--;
        if (i == 0) {
            inner = points;
            outer = second;
        }
        vertex->x = inner->x;
        vertex->y = inner->y;
        vertex->z = inner->w;
        if (i & 1)
            vertex->uv = image[phase].uv0;
        else
            vertex->uv = image[phase].uv1;
        vertex->color = color;
        prefetch(vertex);
        vertex++;
    }
    vertex->parameter = SC_TA_VERTEX_END;
    vertex->x = outer->x;
    vertex->y = outer->y;
    vertex->z = outer->w;
    if (i & 1)
        vertex->uv = image[phase].uv2;
    else
        vertex->uv = image[phase].uv3;
    vertex->color = color;
    prefetch(vertex);
    vertex++;
    system = &g_system;
    if (!system->split || (((int *)ring)[-2] & 1) == system->side) {
        unsigned int word;

        word = QUEUE_AREA;
        word &= *list;
        word |= (unsigned int)vertex & QUEUE_OFFSET;
        *list = word;
    }
}

/* Start a halo at a point; a negative kind runs it backwards. */
void effect_start_halo(Fighter *fighter, Vec4 *place, register int kind)
{
    register Halo *halo;
    Mtx *matrix;
    Light *light;
    register float x;
    float y;
    Vec4 *scale;

    halo = effect_alloc(7);
    if (halo) {
        halo->fighter = fighter;
        halo->time = 16;
        if (kind < 0) {
            halo->back = 1;
            kind = -kind;
        } else
            halo->back = 0;
        halo->kind = kind;
        matrix = &halo->matrix;
        light = &halo->light;
        math_mtx_rot_zyx(matrix, 0.0f, 0.25f, 0.0f);
        scale = &g_effect_scratch_vec;
        scale->x = scale->y = scale->z = 4.096f;
        math_matrix_scale_axes(matrix, scale);
        matrix->place.x = place->x;
        matrix->place.y = place->y;
        matrix->place.z = place->z;
        matrix->place.w = 1.0f;
        math_mtx_copy_rot(light, matrix);
        y = g_render_state.view_scale * g_render_state.screen_scale_y;
        x = g_render_state.view_scale * g_render_state.screen_scale_x;
        light->m00 *= x;
        light->m10 *= x;
        light->m20 *= x;
        light->m01 *= y;
        light->m11 *= y;
        light->m21 *= y;
        halo->gray = 0xC6000;
        halo->gray_step = 0xC600;
    }
}
