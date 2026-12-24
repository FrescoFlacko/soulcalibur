/* @unit 8c0afde0-8c0b0140 -round=zero -speed */
#include "game/sc_ui_defs.h"
/* Moves and draws the shock wave of a hit. */
#include <machine.h>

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
    float x, y, z, w;
} Mtx;

/* A strip vertex as the graphics chip reads it. */
typedef struct {
    unsigned int parameter;
    float x, y, z;
    unsigned int uv;
    int unk_14;
    unsigned int color;
    unsigned int offset;
} Vertex;

typedef struct {
    unsigned int parameter, mode, tsp, texture;
    int unk_10[4];
} Header;

typedef struct {
    unsigned char texture, palette;
    unsigned int uv[4]; /* 0x04 */
    int unk_14[5];
} Frame;

typedef struct {
    int unk_00[7];
    unsigned int address; /* 0x1C */
    int unk_20[2];
} Texture;

typedef struct {
    void *fighter;
    int time;
    int unk_08;
    int unk_0C[4];
    Mtx matrix; /* 0x1C */
    Mtx second; /* 0x5C */
    int color; /* 0x9C */
    int color_step;
    Frame *frame;
    int flat;
} Wave;

/* Frame and scratch matrix. */
typedef struct {
    int unk_00[9];
    Mtx matrix; /* 0x24 */
    int unk_64[4];
    int frame; /* 0x74 */
} Fog;

typedef struct {
    char unk_000[0xC4];
    int side; /* 0xC4 */
    char unk_0C8[0x460 - 0xC8];
    int split; /* 0x460 */
} System;

extern Vec4 g_shock_wave_growth_scale;
extern Fog g_file_work;
extern Mtx g_view_matrix;
extern Vec4 g_effect_points[];
extern char g_effect_wave_circle[];
extern char *g_vertex_buffer_desc;
extern Texture g_effect_textures[];
extern System g_system;
extern int g_system_paused;
extern void math_mtx_mul(Mtx *to, Mtx *a, Mtx *b);
extern void math_mtx_mul_rot(Mtx *to, Mtx *a, Mtx *b);
extern void math_mtx_rot_y(Mtx *matrix, float angle);
extern void math_mtx_rot_x(Mtx *matrix, float angle);
extern void math_matrix_scale_axes(Mtx *matrix, Vec4 *scale);
extern void math_project_points(void *source, Vec4 *points, int count);
void effect_draw_wave_strip(Vec4 *point, Frame *frame, unsigned int color, int count, Wave *wave);

#define GRAY(x)                                                                      \
    ((unsigned char)(x) << 24 | (unsigned char)(x) << 16 | (unsigned char)(x) << 8 | \
     (unsigned char)(x))

/* Draw a shock wave; -1 when it is over. */
int effect_update_shock_wave(Wave *wave)
{
    Frame *image;
    unsigned int color;
    Mtx view;
    Vec4 scale;
    register Mtx *matrix;
    register Mtx *from;
    Vec4 *points;
    register int gray;

    scale = g_shock_wave_growth_scale;
    from = &wave->matrix;
    points = g_effect_points;
    matrix = &g_file_work.matrix;
    math_mtx_mul(matrix, from, &wave->second);
    matrix->x = from->x;
    matrix->y = from->y;
    matrix->z = from->z;
    matrix->w = 1.0f;
    from = &view;
    math_mtx_mul(from, &g_view_matrix, matrix);
    ld_ext((void *)from);
    math_project_points(g_effect_wave_circle, points, 18);
    points->x;
    gray = wave->color >> 12;
    color = GRAY(gray);
    image = &wave->frame[g_file_work.frame & 3];
    effect_draw_wave_strip(points, image, color, 9, wave);
    if (!g_system_paused) {
        wave->time--;
        wave->color -= wave->color_step;
        math_matrix_scale_axes(&wave->matrix, &scale);
        from = &g_file_work.matrix;
        if (!wave->flat)
            math_mtx_rot_y(from, 0.00390625f);
        else
            math_mtx_rot_x(from, 0.0078125f);
        matrix = &wave->second;
        math_mtx_mul_rot(matrix, from, matrix);
    }
    if (wave->time == 0)
        return -1;
    return 0;
}

/* A strip of textured points. */
void effect_draw_wave_strip(Vec4 *point, Frame *frame, unsigned int color, int count, Wave *wave)
{
    unsigned int *list;
    register Header *header;
    Vertex *vertex;
    Vertex *next;
    register Texture *texture;

    list = (unsigned int *)(g_vertex_buffer_desc + 8);
    QACR0 = (QACR1 = *list >> 24);
    header = (Header *)((*list & QUEUE_OFFSET) | STORE_QUEUE);
    header->parameter = 0x8080000B;
    header->mode = 0x8EC00000;
    header->tsp = 0x8491A0ED;
    texture = &g_effect_textures[frame->texture];
    header->texture =
        ((texture->address >> 3) & SC_TCW_ADDRESS) | (frame->palette << 21) | SC_TCW_PALETTE_4BIT;
    prefetch(header);
    header++;
    vertex = (Vertex *)header;
    count--;
    vertex->parameter = (next = vertex + 1)->parameter = SC_TA_VERTEX;
    vertex->x = point->x;
    vertex->y = point->y;
    vertex->z = point->w;
    if ((char)(count & 1))
        vertex->uv = frame->uv[0];
    else
        vertex->uv = frame->uv[1];
    vertex->color = color;
    vertex->offset = next->offset = 0;
    prefetch(vertex);
    vertex++;
    point++;
    while (count > 0) {
        vertex->x = point->x;
        vertex->y = point->y;
        vertex->z = point->w;
        if (count & 1)
            vertex->uv = frame->uv[2];
        else
            vertex->uv = frame->uv[3];
        vertex->color = color;
        prefetch(vertex);
        vertex++;
        point++;
        count--;
        vertex->x = point->x;
        vertex->y = point->y;
        vertex->z = point->w;
        if (count & 1)
            vertex->uv = frame->uv[0];
        else
            vertex->uv = frame->uv[1];
        vertex->color = color;
        prefetch(vertex);
        vertex++;
        point++;
    }
    vertex->parameter = SC_TA_VERTEX_END;
    vertex->x = point->x;
    vertex->y = point->y;
    vertex->z = point->w;
    if (count & 1)
        vertex->uv = frame->uv[0];
    else
        vertex->uv = frame->uv[1];
    vertex->color = color;
    prefetch(vertex);
    vertex++;
    if (!g_system.split || (((int *)wave)[-2] & 1) == g_system.side) {
        unsigned int word = QUEUE_AREA;
        word &= *list;
        word |= (unsigned int)vertex & QUEUE_OFFSET;
        *list = word;
    }
}
