/* @unit 8c0631c0-8c0639a0 @fill NOP -round=zero -speed */
/* Plain shapes on the screen: boxes, gradients, outlines and lines. */
#include "game/sc_ui_defs.h"

#define STORE_QUEUE 0xE0000000          /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF          /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000           /* the bits kept in the write pointer */

#define prefetch(p) _builtin_prefetch(p)
#define QACR0 (*(unsigned *)0xff000038)
#define QACR1 (*(unsigned *)0xff00003c)

typedef struct {
    float x, y, w, h, z;
} Box;

typedef struct {
    float x, y, z;
} Vec3;

typedef struct {
    unsigned pcw;
    unsigned isp;
    unsigned tsp;
    unsigned tcw;
    unsigned color;
    unsigned pad[3];
} Header;

typedef struct {
    unsigned pcw;
    float x0, y0, z0;
    float x1, y1, z1;
    float x2, y2, z2;
    float x3, y3;
    unsigned pad[4];
} Sprite;

typedef struct {
    unsigned pcw;
    float x, y, z;
    unsigned pad0, pad1;
    unsigned color;
    unsigned pad2;
} Vertex;

extern unsigned *g_vertex_buffer_desc;
extern Header g_render_box_header;

#pragma inline_asm(rsqrt2_asm)
static float rsqrt2_asm(float x, float y)
{
    FLDI0 FR6
    FLDI0 FR7
    FIPR FV4, FV4
    FSRRA FR7
    FMOV FR7, FR0
}

#pragma inline_asm(copy32_asm)
static void copy32_asm(void *source, void *dest)
{
    FSCHG
    FMOV @R4+, DR0
    FMOV @R4+, DR2
    FMOV @R4+, DR4
    FMOV @R4+, DR6
    ADD #32, R5
    FMOV DR6, @-R5
    FMOV DR4, @-R5
    FMOV DR2, @-R5
    FMOV DR0, @-R5
    FSCHG
}

float math_inverse_length_2d(float x, float y)
{
    return rsqrt2_asm(x, y);
}

void render_fill_box(Box *box, unsigned color, int list)
{
    register unsigned **table;
    unsigned *write_place;
    unsigned current;
    Header *header;
    Sprite *sprite;
    float x, y;

    table = &g_vertex_buffer_desc;
    write_place = *table + list;
    current = *write_place;
    QACR0 = QACR1 = current >> 24;
    header = (Header *)((current & QUEUE_OFFSET) | STORE_QUEUE);
    copy32_asm(&g_render_box_header, header);
    header->color = color;
    prefetch(header);

    sprite = (Sprite *)(header + 1);
    sprite->z0 = sprite->z1 = sprite->z2 = box->z;
    x = box->x;
    sprite->x0 = sprite->x3 = x;
    sprite->x1 = sprite->x2 = x + box->w;
    y = box->y;
    sprite->y0 = sprite->y1 = y;
    sprite->y2 = sprite->y3 = y + box->h;
    sprite->pcw = SC_TA_VERTEX_END;
    prefetch(sprite);
    prefetch((char *)sprite + SC_CACHE_LINE);
    *write_place = current + 96;
}

/* Draws a box with a colour at each corner. mode is the polygon list (0 opaque, 2 translucent), with a clipping
 * mode in its upper half; blend is the pair of blend factors, 0 for the usual one of the list. */
void render_gradient_box(Box *box, unsigned *colors, unsigned mode, unsigned blend)
{
    unsigned clip;
    unsigned *list;
    Header *header;
    Vertex *vertex;
    float x0, y0, right, bottom;

    clip = mode >> 16;
    if (clip != 0) {
        if (clip == 1) {
            clip = 0x00020000;
        } else {
            clip = 0x00030000;
        }
        mode &= 7;
    }
    if (blend == 0) {
        if (mode == 0) {
            blend = SC_BLEND_OPAQUE;
        } else {
            blend = SC_BLEND_ALPHA;
        }
    }

    list = g_vertex_buffer_desc + mode;
    QACR0 = QACR1 = *list >> 24;
    /* The header, written through the store queue. */
    header = (Header *)((*list & QUEUE_OFFSET) | STORE_QUEUE);
    header->pcw = clip | 0x80880002;
    header->isp = 0xc8800000;
    header->tsp = blend | 0x009020c0;
    header->tcw = 0;
    prefetch(header);

    x0 = box->x;
    y0 = box->y;
    right = x0 + box->w;
    bottom = y0 + box->h;
    if (0) box->y = y0; /* SHC regalloc barrier */
    header++;
    vertex = (Vertex *)header;
    vertex[0].pcw = vertex[1].pcw = SC_TA_VERTEX;
    vertex[0].z = vertex[1].z = box->z;

    vertex->x = x0;
    vertex->y = y0;
    vertex->color = *colors++;
    prefetch(vertex);
    vertex++;

    vertex->x = right;
    vertex->y = y0;
    vertex->color = *colors++;
    prefetch(vertex);
    vertex++;

    vertex->x = x0;
    vertex->y = bottom;
    vertex->color = *colors++;
    prefetch(vertex);
    vertex++;

    vertex->pcw = SC_TA_VERTEX_END;
    vertex->x = right;
    vertex->y = bottom;
    vertex->color = *colors;
    prefetch(vertex);
    vertex++;

    {
        register unsigned mask = QUEUE_AREA;
        *list = (*list & mask) | ((unsigned)vertex & QUEUE_OFFSET);
    }
}

void render_line(register Vec3 *start, Vec3 *end, unsigned color, int list)
{
    unsigned **table;
    register unsigned *write_place;
    register unsigned current;
    register Header *header;
    register Sprite *sprite;
    float dx, dy, inv;
    float x, y;

    table = &g_vertex_buffer_desc;
    write_place = *table + list;
    current = *write_place;
    QACR0 = QACR1 = current >> 24;
    header = (Header *)((current & QUEUE_OFFSET) | STORE_QUEUE);
    copy32_asm(&g_render_box_header, header);
    header->color = color;
    prefetch(header);

    sprite = (Sprite *)(header + 1);
    sprite->z0 = sprite->z1 = sprite->z2 = start->z;
    dy = end->x - start->x;
    dx = start->y - end->y;
    inv = rsqrt2_asm(dx, dy);
    dx *= inv;
    dy = dy * inv;

    y = start->y;
    x = start->x;
    sprite->x0 = x - dx;
    sprite->y0 = y - dy;
    sprite->x3 = dx + x;
    sprite->y3 = dy + y;

    x = end->x;
    y = end->y;
    sprite->x1 = x - dx;
    sprite->y1 = y - dy;
    sprite->x2 = dx + x;
    sprite->y2 = dy + y;

    sprite->pcw = SC_TA_VERTEX_END;
    prefetch(sprite);
    prefetch((char *)sprite + SC_CACHE_LINE);
    *write_place = current + 96;
}

void render_line_wide(Vec3 *start, Vec3 *end, unsigned color, int list, register int width)
{
    unsigned **table;
    register unsigned *write_place;
    register unsigned current;
    register Header *header;
    register Sprite *sprite;
    float dx, dy, inv;
    float x, y;

    table = &g_vertex_buffer_desc;
    write_place = *table + list;
    current = *write_place;
    QACR0 = QACR1 = current >> 24;
    header = (Header *)((current & QUEUE_OFFSET) | STORE_QUEUE);
    copy32_asm(&g_render_box_header, header);
    header->color = color;
    prefetch(header);

    sprite = (Sprite *)(header + 1);
    sprite->z0 = sprite->z1 = sprite->z2 = start->z;
    dy = end->x - start->x;
    dx = start->y - end->y;
    if (width > 1) {
        width = width >> 1;
    } else {
        width = 1;
    }
    inv = rsqrt2_asm(dx, dy) * (float)width;
    dx *= inv;
    dy = dy * inv;

    y = start->y;
    x = start->x;
    if (0) sprite->x0 = x; /* SHC regalloc barrier */
    sprite->x0 = x - dx;
    sprite->y0 = y - dy;
    sprite->x3 = dx + x;
    sprite->y3 = dy + y;

    x = end->x;
    y = end->y;
    sprite->x1 = x - dx;
    sprite->y1 = y - dy;
    sprite->x2 = dx + x;
    sprite->y2 = dy + y;
    if (0) sprite->x2 = start->x; /* SHC regalloc barrier */

    sprite->pcw = SC_TA_VERTEX_END;
    prefetch(sprite);
    prefetch((char *)sprite + SC_CACHE_LINE);
    *write_place = current + 96;
}

void render_box_outline(Box *box, unsigned color, int list)
{
    Box edge;

    edge.x = box->x;
    edge.y = box->y;
    edge.z = box->z;
    edge.w = box->w;
    edge.h = 1.0f;
    render_fill_box(&edge, color, list);

    edge.y = box->y + box->h - 1.0f;
    render_fill_box(&edge, color, list);

    edge.y = box->y;
    edge.w = 1.0f;
    edge.h = box->h;
    render_fill_box(&edge, color, list);

    edge.x += box->w - 1.0f;
    render_fill_box(&edge, color, list);
}

unsigned render_submit_packet(unsigned **table, void *source, int list, unsigned size)
{
    unsigned *write_place;
    unsigned current;
    unsigned char *dest;
    int two_blocks;

    write_place = *table + list;
    current = *write_place;
    QACR0 = QACR1 = current >> 24;
    dest = (unsigned char *)((current & QUEUE_OFFSET) | STORE_QUEUE);
    copy32_asm(source, dest);
    two_blocks = size & 64;
    if (two_blocks) {
        copy32_asm((unsigned char *)source + 32, dest + 32);
    }
    prefetch(dest);
    if (two_blocks) {
        prefetch(dest + SC_CACHE_LINE);
    }
    return current + size;
}

/* Draws a line of the given width from p0 to p1, as a thin quad that blends from color0 to color1. It is opaque if
 * both colours are. A negative width, -1 - width, uses the depth of both ends instead of only the first. */
void render_line_gradient(Vec3 *from, Vec3 *to, unsigned color0, unsigned color1, unsigned blend, int width)
{
    int z_mode;
    int list;
    unsigned *buffer;
    Header *header;
    Vertex *vertex;
    float across_x, across_y, length_scale;
    register float half_width;
    float start_x, start_y, end_x, end_y;

    z_mode = 0;
    if (width < 0) {
        z_mode = 1;
        width = -1 - width;
    }
    if ((color0 >> 24) == 0xff && (color1 >> 24) == 0xff) {
        list = 0;
        blend = SC_BLEND_OPAQUE;
    } else {
        list = 2;
        if (blend == 0) {
            blend = SC_BLEND_ALPHA;
        }
    }

    buffer = g_vertex_buffer_desc + list;
    QACR0 = QACR1 = *buffer >> 24;
    header = (Header *)((*buffer & QUEUE_OFFSET) | STORE_QUEUE);
    header->pcw = 0x80840002;
    header->isp = SC_ISP_DEPTH_GEQUAL;
    header->tsp = blend | 0x0091a0c0;
    header->tcw = 0;
    prefetch(header);

    header++;
    vertex = (Vertex *)header;
    vertex[0].pcw = vertex[1].pcw = SC_TA_VERTEX;
    vertex[0].color = color0;
    vertex[1].color = color1;
    if (z_mode) {
        vertex[0].z = from->z;
        vertex[1].z = to->z;
    } else {
        vertex[0].z = vertex[1].z = from->z;
    }

    /* Half the width, at a right angle to the line. */
    across_y = to->x - from->x;
    across_x = from->y - to->y;
    if (width > 1) {
        width >>= 1;
        half_width = (float)width;
    } else if (width == 1) {
        half_width = 1.0f;
    } else {
        half_width = 0.5f;
    }

    length_scale = rsqrt2_asm(across_x, across_y) * half_width;
    across_x *= length_scale;
    across_y = across_y * length_scale;

    start_y = from->y;
    start_x = from->x;
    vertex->x = start_x - across_x;
    vertex->y = start_y - across_y;
    prefetch(vertex);
    vertex++;

    end_x = to->x;
    end_y = to->y;
    vertex->x = end_x - across_x;
    vertex->y = end_y - across_y;
    prefetch(vertex);
    vertex++;

    vertex->x = across_x + start_x;
    vertex->y = across_y + start_y;
    prefetch(vertex);
    vertex++;

    vertex->pcw = SC_TA_VERTEX_END;
    vertex->x = across_x + end_x;
    vertex->y = across_y + end_y;
    prefetch(vertex);
    vertex++;
    if (0) { /* SHC regalloc barrier */
        vertex->x = from->x + start_x + start_y;
        vertex->color = width;
    }

    {
        register unsigned mask = QUEUE_AREA;
        *buffer = (*buffer & mask) | ((unsigned)vertex & QUEUE_OFFSET);
    }
}
