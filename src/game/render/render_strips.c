/* @unit 8c0ef6c0-8c0f09c0 @data 8c136eb8-8c136ec8 -round=zero -speed */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

#define PACKET_BYTES 32
#define GRID 16 /* the soft-edged picture is a grid of 16x16 cells */
#define EDGE_NEAR 600.0f
#define EDGE_FAR 2900.0f
#define OPAQUE_TEXTURE_PCW 0x8088008A
#define RECT_PCW 0x8280000A
#define RECT_OPAQUE_PCW 0x8080000A
#define RECT_OFFSET_PCW 0x8280000E
#define RECT_OPAQUE_OFFSET_PCW 0x8080000E

#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

/* Triangle strips written to the tile accelerator through the store queues. */
typedef struct {
    unsigned int cmd;
    float x, y, z;
    float u, v;
    unsigned int color;
    unsigned int offset;
} TaVertex;

typedef struct {
    unsigned int word[8];
} TaHeader;

typedef struct {
    float x, y, z, w;
} Point;

typedef struct {
    float u, v;
    float unk_8, unk_C;
} TexCoord;

typedef struct {
    float x, y;
    float w, h;
    float u, v;
    float du, dv;
    float z;
    unsigned int *color;
    unsigned int tsp, tcw;
} TaRect;

typedef union {
    unsigned int argb;
    unsigned char b[4];
} PackedArgb;

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)

extern unsigned int *g_vertex_buffer_desc; /* write position of each list, area in the top bits */

void render_submit_color_strip(Point *point, unsigned int *color, int count, int list,
                               unsigned int pcw, unsigned int isp, unsigned int tsp)
{
    register unsigned int *write_place = &g_vertex_buffer_desc[list];
    TaVertex *vertex;
    register unsigned int queue;
    register int i;
    register int last;

    QACR0 = QACR1 = *write_place >> 24;
    queue = *write_place;
    queue &= 0x3FFFFFF;
    queue |= STORE_QUEUE;
    ((TaHeader *)queue)->word[0] = pcw;
    ((TaHeader *)queue)->word[1] = isp;
    ((TaHeader *)queue)->word[2] = tsp;
    ((TaHeader *)queue)->word[3] = 0;
    prefetch((void *)queue);
    queue += PACKET_BYTES;
    vertex = (TaVertex *)queue;
    vertex->cmd = (vertex + 1)->cmd = SC_TA_VERTEX;
    for (i = 0, last = count - 1; i < last; i++) {
        vertex->x = point->x;
        vertex->y = point->y;
        vertex->z = point->z;
        vertex->color = *color++;
        prefetch(vertex);
        vertex++;
        point++;
    }
    vertex->cmd = SC_TA_VERTEX_END;
    vertex->x = point->x;
    vertex->y = point->y;
    vertex->z = point->z;
    vertex->color = *color;
    prefetch(vertex);
    vertex++;
    queue = QUEUE_AREA;
    queue &= *write_place;
    queue |= (unsigned int)vertex & QUEUE_OFFSET;
    *write_place = queue;
}

void render_submit_texture_strip(Point *point, TexCoord *texcoord, unsigned int *color, int count,
                                 int list, unsigned int pcw, unsigned int isp, unsigned int tsp,
                                 unsigned int tcw)
{
    register unsigned int *write_place = &g_vertex_buffer_desc[list];
    TaVertex *vertex;
    register unsigned int queue;
    register int i;
    register int last;

    QACR0 = QACR1 = *write_place >> 24;
    queue = *write_place;
    queue &= 0x3FFFFFF;
    queue |= STORE_QUEUE;
    ((TaHeader *)queue)->word[0] = pcw;
    ((TaHeader *)queue)->word[1] = isp;
    ((TaHeader *)queue)->word[2] = tsp;
    ((TaHeader *)queue)->word[3] = tcw;
    prefetch((void *)queue);
    queue += PACKET_BYTES;
    vertex = (TaVertex *)queue;
    vertex->cmd = (vertex + 1)->cmd = SC_TA_VERTEX;
    for (i = 0, last = count - 1; i < last; i++) {
        vertex->x = point->x;
        vertex->y = point->y;
        vertex->z = point->z;
        vertex->u = texcoord->u;
        vertex->v = texcoord->v;
        vertex->color = *color++;
        prefetch(vertex);
        point++;
        vertex++;
        texcoord++;
    }
    vertex->cmd = SC_TA_VERTEX_END;
    vertex->x = point->x;
    vertex->y = point->y;
    vertex->z = point->z;
    vertex->u = texcoord->u;
    vertex->v = texcoord->v;
    vertex->color = *color;
    prefetch(vertex);
    vertex++;
    queue = QUEUE_AREA;
    queue &= *write_place;
    queue |= (unsigned int)vertex & QUEUE_OFFSET;
    *write_place = queue;
}

void render_submit_texture_rect(TaRect *rect, register unsigned int offset, int list,
                                unsigned int pcw, unsigned int isp)
{
    unsigned int *write_place = &g_vertex_buffer_desc[list];
    TaVertex *queue;
    register unsigned int next_place;
    TaVertex *vertex;

    QACR0 = QACR1 = *write_place >> 24;
    queue = (TaVertex *)((*write_place & QUEUE_OFFSET) | STORE_QUEUE);
    ((TaHeader *)queue)->word[0] = pcw;
    ((TaHeader *)queue)->word[1] = isp;
    ((TaHeader *)queue)->word[2] = rect->tsp;
    ((TaHeader *)queue)->word[3] = rect->tcw;
    prefetch(queue);
    queue++;
    vertex = queue;
    queue++;
    vertex->cmd = queue->cmd = SC_TA_VERTEX;
    vertex->offset = queue->offset = offset;
    vertex->z = queue->z = rect->z;
    vertex->x = rect->x;
    vertex->y = rect->y;
    vertex->u = rect->u;
    vertex->v = rect->v;
    vertex->color = rect->color[0];
    prefetch(vertex);
    vertex++;
    vertex->x = rect->x + rect->w;
    vertex->y = rect->y;
    vertex->u = rect->u + rect->du;
    vertex->v = rect->v;
    vertex->color = rect->color[1];
    prefetch(vertex);
    vertex++;
    vertex->x = rect->x;
    vertex->y = rect->y + rect->h;
    vertex->u = rect->u;
    vertex->v = rect->v + rect->dv;
    vertex->color = rect->color[2];
    prefetch(vertex);
    vertex++;
    vertex->cmd = SC_TA_VERTEX_END;
    vertex->x = rect->x + rect->w;
    vertex->y = rect->y + rect->h;
    vertex->u = rect->u + rect->du;
    vertex->v = rect->v + rect->dv;
    vertex->color = rect->color[3];
    prefetch(vertex);
    vertex++;
    next_place = QUEUE_AREA;
    next_place &= *write_place;
    next_place |= (unsigned int)vertex & QUEUE_OFFSET;
    *write_place = next_place;
}

void render_strip_opaque(Point *points, unsigned int *color, int count)
{
    render_submit_color_strip(points, color, count, 0, SC_PCW_COLOR_STRIP, SC_ISP_DEPTH_GEQUAL,
                              SC_TSP_OPAQUE_COLOR);
}

void render_strip_opaque_clipped(Point *points, unsigned int *color, int count)
{
    render_submit_color_strip(points, color, count, 0, SC_PCW_COLOR_STRIP_CLIPPED,
                              SC_ISP_DEPTH_GEQUAL, SC_TSP_OPAQUE_COLOR);
}

void render_strip_translucent(Point *points, unsigned int *color, int count)
{
    render_submit_color_strip(points, color, count, 2, SC_PCW_COLOR_STRIP, SC_ISP_DEPTH_GEQUAL,
                              SC_TSP_ALPHA_COLOR);
}

void render_strip_translucent_clipped(Point *points, unsigned int *color, int count)
{
    render_submit_color_strip(points, color, count, 2, SC_PCW_COLOR_STRIP_CLIPPED,
                              SC_ISP_DEPTH_GEQUAL, SC_TSP_ALPHA_COLOR);
}

void render_strip_opaque_depth_always(Point *points, register unsigned int *color, int count)
{
    render_submit_color_strip(points, color, count, 0, SC_PCW_COLOR_STRIP, SC_ISP_DEPTH_ALWAYS,
                              SC_TSP_OPAQUE_COLOR);
}

void render_strip_translucent_textured(Point *points, TexCoord *texcoords, unsigned int *color,
                                       int count, unsigned int tsp, unsigned int tcw)
{
    render_submit_texture_strip(points, texcoords, color, count, 2, SC_PCW_TEXTURE_STRIP,
                                SC_ISP_DEPTH_GEQUAL, tsp, tcw);
}

void render_strip_opaque_textured(Point *points, TexCoord *texcoords, unsigned int *color,
                                  int count, unsigned int tsp, unsigned int tcw)
{
    render_submit_texture_strip(points, texcoords, color, count, 0, OPAQUE_TEXTURE_PCW,
                                SC_ISP_DEPTH_GEQUAL, tsp, tcw);
}

void render_rect_translucent_textured(register TaRect *rect)
{
    render_submit_texture_rect(rect, 0, 2, RECT_PCW, SC_ISP_DEPTH_GREATER);
}

void render_rect_opaque_textured(TaRect *rect)
{
    render_submit_texture_rect(rect, 0, 0, RECT_OPAQUE_PCW, SC_ISP_DEPTH_GREATER);
}

void render_rect_translucent_offset(TaRect *rect, unsigned char alpha)
{
    register PackedArgb packed_argb;

    packed_argb.argb = 0;
    packed_argb.b[3] = alpha;
    render_submit_texture_rect(rect, packed_argb.argb, 2, RECT_OFFSET_PCW, SC_ISP_DEPTH_GREATER);
}

void render_rect_opaque_offset(TaRect *rect, unsigned char alpha)
{
    PackedArgb packed_argb;

    packed_argb.argb = 0;
    packed_argb.b[3] = alpha;
    render_submit_texture_rect(rect, packed_argb.argb, 0, RECT_OPAQUE_OFFSET_PCW,
                               SC_ISP_DEPTH_GREATER);
}

typedef struct {
    float x, y;
    float w, h;
    float z;
    float u, v;
    float du, dv;
    float light0_x;
    float light0_y;
    float light0_power;
    float light0_scale;
    float light1_x;
    float light1_y;
    float light1_power;
    float light1_scale;
    float base_alpha;
    float min_alpha;
    float max_alpha;
    unsigned int tsp, tcw;
} SoftPicture;

/* Draws the soft-edge overlay: two falloff sources on a 17x17 grid, blurred, then 16x16 strips with the result as alpha. */
void render_draw_soft_edge_picture(SoftPicture *picture)
{
    float grid1[17][17];
    float grid2[17][17];
    Point v[4];
    TexCoord uv[4];
    float min_d, max_d;
    float step_x, step_y;
    int x, y;

    min_d = EDGE_NEAR / picture->w / picture->h;
    max_d = EDGE_FAR / picture->w / picture->h;
    step_x = 1.0f / (float)GRID;
    step_y = 1.0f / (float)GRID;

    for (y = 0; y <= GRID; y++) {
        for (x = 0; x <= GRID; x++) {
            float at_x = (float)x * step_x;
            float at_y = (float)y * step_y;
            float light0, light1, alpha;

            if (picture->light0_power != 0.0f) {
                float distance = (at_x - picture->light0_x) * (at_x - picture->light0_x) +
                                 (at_y - picture->light0_y) * (at_y - picture->light0_y);

                if (distance < min_d)
                    distance -= distance - min_d;
                if (distance > max_d)
                    distance += distance - max_d;
                light0 = picture->light0_scale / distance * picture->light0_power;
            } else {
                light0 = 0.0f;
            }
            if (picture->light1_power != 0.0f) {
                float distance = (at_x - picture->light1_x) * (at_x - picture->light1_x) +
                                 (at_y - picture->light1_y) * (at_y - picture->light1_y);

                if (distance < min_d)
                    distance -= distance - min_d;
                if (distance > max_d)
                    distance += distance - max_d;
                light1 = picture->light1_scale / distance * picture->light1_power;
            } else {
                light1 = 0.0f;
            }
            alpha = picture->base_alpha + light0 + light1;
            if (alpha < picture->min_alpha)
                alpha = picture->min_alpha;
            if (alpha > picture->max_alpha)
                alpha = picture->max_alpha;
            grid1[y][x] = alpha;
        }
    }

    for (y = 0; y <= GRID; y++) {
        for (x = 0; x <= GRID; x++) {
            int left, right, above, below;

            if (x != 0)
                left = x - 1;
            else
                left = 0;
            if (x != GRID)
                right = x + 1;
            else
                right = GRID;
            if (y != 0)
                above = y - 1;
            else
                above = 0;
            if (y != GRID)
                below = y + 1;
            else
                below = GRID;

            grid2[y][x] = (grid1[above][left] + grid1[above][x] + grid1[above][right] +
                           grid1[y][left] + grid1[y][x] + grid1[y][right] + grid1[below][left] +
                           grid1[below][x] + grid1[below][right]) /
                          9.0f;
        }
    }

    {
        struct {
            unsigned char b, g, r, a;
        } corner_color[4] = {{0xE8, 0xE8, 0xE8, 0xFF},
                             {0xE8, 0xE8, 0xE8, 0xFF},
                             {0xE8, 0xE8, 0xE8, 0xFF},
                             {0xE8, 0xE8, 0xE8, 0xFF}};
        float left_x, top_y, left_u, top_v, right_x, bottom_y, right_u, bottom_v;
        float dx, dy, step_u, step_v;

        dx = picture->w / (float)GRID;
        dy = picture->h / (float)GRID;
        step_u = picture->du / (float)GRID;
        step_v = picture->dv / (float)GRID;
        v[0].z = v[1].z = v[2].z = v[3].z = picture->z;

        for (y = 0; y < GRID; y++) {
            float *upper = grid2[y];
            float *lower = grid2[y + 1];
            for (x = 0; x < GRID; x++, upper++, lower++) {
                left_x = picture->x + (float)x * dx;
                right_x = left_x + dx;
                top_y = picture->y + (float)y * dy;
                bottom_y = top_y + dy;
                left_u = picture->u + (float)x * step_u;
                right_u = left_u + step_u;
                top_v = picture->v + (float)y * step_v;
                bottom_v = top_v + step_v;

                v[0].x = left_x;
                v[0].y = top_y;
                v[1].x = left_x;
                v[1].y = bottom_y;
                v[2].x = right_x;
                v[2].y = top_y;
                v[3].x = right_x;
                v[3].y = bottom_y;

                uv[0].u = left_u;
                uv[0].v = top_v;
                uv[1].u = left_u;
                uv[1].v = bottom_v;
                uv[2].u = right_u;
                uv[2].v = top_v;
                uv[3].u = right_u;
                uv[3].v = bottom_v;

                corner_color[0].a = (unsigned char)(upper[0] * SC_COLOR_MAX_F);
                corner_color[1].a = (unsigned char)(lower[0] * SC_COLOR_MAX_F);
                corner_color[2].a = (unsigned char)(upper[1] * SC_COLOR_MAX_F);
                corner_color[3].a = (unsigned char)(lower[1] * SC_COLOR_MAX_F);

                render_submit_texture_strip(v, uv, (unsigned int *)corner_color, 4, 2,
                                            SC_PCW_TEXTURE_STRIP, SC_ISP_DEPTH_GEQUAL, picture->tsp,
                                            picture->tcw);
            }
        }
    }
}