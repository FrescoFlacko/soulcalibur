/* @unit 8c0cbd60-8c0cc820 -round=zero -speed */
#include "game/opening_setup.h"
#include "game/sc_ui_defs.h"

#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

/* Draws one textured rectangle straight into the tile accelerator through the store queues.
   render_draw_palette_sprite is the same with a colour palette.  The file also holds a matrix
   scale and an insertion sort of (id, key) pairs. */

/* The store queues take the high address bits separately. */
#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */

/* First words of a sprite header: list type, depth test, blending and texture. */
#define HEADER_OPAQUE 0x8080000A
#define HEADER_OPAQUE_PALETTE 0x8080008A
#define HEADER_TRANSLUCENT 0x8280000A
#define DEPTH_GREATER 0x88000000
#define TEXTURE_OPAQUE 0x20B1A0C0 /* source one, target zero */
#define TEXTURE_TRANSLUCENT 0x94B1A0C0 /* source alpha, target one minus alpha */
#define TEXTURE_ADDRESS(tex) ((tex)->address >> 3 & 0x1FFFFF)

/* Makes no code: the extra uses only weigh on the register allocator of the SHC compiler. */
#define SHC_KEEP(temp, place) \
    if (0) {                  \
        temp = place;         \
        place = temp;         \
    }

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
    unsigned int unk_1C;
} Vertex;

typedef struct {
    int id;
    unsigned int key;
} SortItem;

extern unsigned int *g_vertex_buffer_desc;
extern Texture g_texture_table[];
extern char g_sprite_texture_width_error_msg[];
extern char g_sprite_texture_height_error_msg[];

/* Full alpha goes to the opaque list, anything less to the translucent list. */
void render_draw_sprite(Sprite *sprite)
{
    float corner_u[4];
    float corner_v[4];
    int unused[1];
    float old_u[4];
    float old_v[4];
    int alpha;
    register float unused_width;
    register float y;
    Texture *texture;
    float *bottom_right_u;
    register unsigned int turns;
    register float z;
    float x;
    int tex_index;
    unsigned int *header;
    unsigned int blue;
    float width;
    unsigned int *writers;
    float *top_right_u;
    unsigned int color;
    float y2;
    unsigned int red;
    register int tex_height;
    register float height;
    float *top_left_v;
    unsigned int i;
    float *bottom_right_v;
    register unsigned int queue_bits;
    Vertex *v;
    unsigned int *write_place;
    float *top_right_v;
    int u_size;
    float x2;
    int v_size;
    float *bottom_left_u;
    float *top_left_u;
    register char raw_alpha;
    register float bright;
    int tex_width;
    unsigned int green;
    float *bottom_left_v;
    /* Only used in code that is never reached: */
    unsigned int unused_rotation1, unused_format1, unused_format2, unused_place1, unused_place2,
        unused_place3;
    register float unused_place4;
    float unused_place5;
    register float unused_place6;
    unsigned int unused_rotation3, unused_rotation2, unused_format6, unused_format7, unused_format8,
        unused_format9;
    float unused_format10, unused_format11;
    unsigned int unused_format3, unused_format4, unused_format5, unused_place7;

    x = sprite->x;
    y = sprite->y;
    z = sprite->z;
    SHC_KEEP(unused_rotation1, sprite->rotation)
    SHC_KEEP(unused_rotation2, sprite->rotation)
    width = sprite->w;
    height = sprite->h;
    tex_index = sprite->tex;
    SHC_KEEP(unused_rotation3, sprite->rotation)
    tex_width = sprite->u;
    tex_height = sprite->v;
    turns = sprite->rotation;
    raw_alpha = sprite->alpha;
    bright = sprite->brightness;
    texture = &g_texture_table[tex_index];
    /* Texture size fields of the header: 8, 16, 32... are 0, 1, 2...; width is 3 bits up. */
    switch (tex_width) {
    case 32:
        u_size = 16;
        break;
    case 64:
        u_size = 24;
        break;
    case 128:
        u_size = 32;
        break;
    case 256:
        u_size = 40;
        break;
    case 512:
        u_size = 48;
        break;
    default:
        debug_print_stub(g_sprite_texture_width_error_msg);
        u_size = 24;
        break;
    }
    SHC_KEEP(unused_format1, texture->format)
    SHC_KEEP(unused_format2, texture->format)
    switch (tex_height) {
    case 32:
        v_size = 2;
        break;
    case 64:
        v_size = 3;
        break;
    case 128:
        v_size = 4;
        break;
    case 256:
        v_size = 5;
        break;
    case 512:
        v_size = 6;
        break;
    default:
        if (0)
            ; /* SHC regalloc barrier */
        debug_print_stub(g_sprite_texture_height_error_msg);
        v_size = 3;
        break;
    }
    SHC_KEEP(unused_format3, texture->format)
    SHC_KEEP(unused_format4, texture->format)
    SHC_KEEP(unused_format5, texture->format)
    if (0) { /* SHC regalloc barrier */
    } else {
    }
    if ((writers = g_vertex_buffer_desc, (alpha = (unsigned char)raw_alpha) == SC_COLOR_MAX)) {
        if (0) { /* SHC regalloc barrier */
            unused_format6 = texture->format;
            texture->format = unused_format6;
            unused_format7 = texture->format;
            texture->format = unused_format7;
            unused_format8 = texture->format;
            texture->format = unused_format8;
            unused_format9 = texture->format;
            texture->format = unused_format9;
            unused_format10 = *(float *)&texture->format;
            *(float *)&texture->format = unused_format10;
            unused_format11 = *(float *)&texture->format;
            *(float *)&texture->format = unused_format11;
            unused_width = *(float *)&texture->format;
            *(float *)&texture->format = unused_width;
            alpha += (int)writers + (u_size | v_size);
        } else {
            write_place = writers;
            if (0) { /* SHC regalloc barrier */
                return;
            } else {
                QACR0 = QACR1 = *write_place >> 24;
                header = (unsigned int *)((*write_place & QUEUE_OFFSET) | STORE_QUEUE);
                header[0] = HEADER_OPAQUE;
                header[1] = DEPTH_GREATER;
                header[2] = u_size | v_size | TEXTURE_OPAQUE;
                header[3] = TEXTURE_ADDRESS(texture) | texture->format;
                if (0) /* SHC regalloc barrier */
                    alpha += *write_place;
            }
        }
    } else {
        write_place = writers + 2;
        QACR0 = QACR1 = *write_place >> 24;
        header = (unsigned int *)((*write_place & QUEUE_OFFSET) | STORE_QUEUE);
        header[0] = HEADER_TRANSLUCENT;
        header[1] = DEPTH_GREATER;
        header[2] = u_size | v_size | TEXTURE_TRANSLUCENT;
        header[3] = TEXTURE_ADDRESS(texture) | texture->format;
    }
    prefetch(header);
    v = (Vertex *)(header + 8);
    SHC_KEEP(unused_place1, *write_place)
    SHC_KEEP(unused_place2, *write_place)
    /* Corners in strip order: top left, top right, bottom left, bottom right. */
    top_left_u = &corner_u[0];
    if (0) /* SHC regalloc barrier */
        *(unsigned int *)corner_v = *write_place;
    SHC_KEEP(unused_place3, *write_place)
    *top_left_u = 0.0f;
    SHC_KEEP(unused_place4, *(float *)write_place)
    top_left_v = corner_v + 0;
    *top_left_v = 0.0f;
    SHC_KEEP(unused_place5, *(float *)write_place)
    top_right_u = &corner_u[1];
    *top_right_u = 1.0f;
    top_right_v = &corner_v[1];
    bottom_left_u = &corner_u[2];
    *top_right_v = 0.0f;
    *bottom_left_u = 0.0f;
    bottom_left_v = &corner_v[2];
    *bottom_left_v = 1.0f;
    bottom_right_u = &corner_u[3];
    *bottom_right_u = 1.0f;
    bottom_right_v = &corner_v[3];
    *bottom_right_v = 1.0f;
    if (0) /* SHC regalloc barrier */
        *(unsigned int *)top_right_v = *write_place;
    if (0) /* SHC regalloc barrier */
        *(unsigned int *)bottom_right_v = *write_place;

    /* Turn the picture by quarter turns: move the texture places between the corners. */
    if (turns) {
        turns &= 3;
        for (i = 0; i < 4; i++) {
            old_u[i] = corner_u[i];
            old_v[i] = corner_v[i];
        }
        switch (turns) {
        case 1:
        default:
            *top_left_u = old_u[2];
            *top_left_v = old_v[2];
            *top_right_u = old_u[0];
            *top_right_v = old_v[0];
            *bottom_left_u = old_u[3];
            *bottom_left_v = old_v[3];
            *bottom_right_u = old_u[1];
            *bottom_right_v = old_v[1];
            break;
        case 2:
            *top_left_u = old_u[3];
            *top_left_v = old_v[3];
            *top_right_u = old_u[2];
            *top_right_v = old_v[2];
            *bottom_left_u = old_u[1];
            *bottom_left_v = old_v[1];
            *bottom_right_u = old_u[0];
            *bottom_right_v = old_v[0];
            break;
        case 3:
            *top_left_u = old_u[1];
            *top_left_v = old_v[1];
            *top_right_u = old_u[3];
            *top_right_v = old_v[3];
            *bottom_left_u = old_u[0];
            *bottom_left_v = old_v[0];
            *bottom_right_u = old_u[2];
            *bottom_right_v = old_v[2];
            break;
        }
    }
    SHC_KEEP(unused_place6, *(float *)write_place)
    red = green = blue = bright * SC_COLOR_MAX_F;
    color = red << 16 | green << 8 | blue;

    /* The four corners; the last one ends the strip. */
    v[0].command = v[1].command = SC_TA_VERTEX;
    v->x = x;
    v->y = y;
    v->z = z;
    v->u = *top_left_u;
    v->v = *top_left_v;
    v->color = alpha << 24 | color;
    prefetch(v);
    v++;
    x2 = x + width;
    v->x = x2;
    v->y = y;
    v->z = z;
    v->u = *top_right_u;
    v->v = *top_right_v;
    v->color = alpha << 24 | color;
    prefetch(v);
    v++;
    y2 = y + height;
    v->x = x;
    v->y = y2;
    v->z = z;
    v->u = *bottom_left_u;
    v->v = *bottom_left_v;
    v->color = alpha << 24 | color;
    prefetch(v);
    v++;
    v->x = x2;
    v->y = y2;
    v->z = z;
    v->u = *bottom_right_u;
    v->v = *bottom_right_v;
    v->color = alpha << 24 | color;
    v->command = SC_TA_VERTEX_END;
    prefetch(v);
    if (0) { /* SHC regalloc barrier */
        unused_place7 = *write_place;
        *write_place = unused_place7;
    } else {
        v++;
        queue_bits = QUEUE_AREA;
        *write_place = (queue_bits & *write_place) | ((unsigned int)v & QUEUE_OFFSET);
    }
}

/* Like render_draw_sprite, with the palette number in the texture word. */
void render_draw_palette_sprite(Quad *sprite)
{
    float corner_u[4];
    float corner_v[4];
    int unused[1];
    float old_u[4];
    float old_v[4];
    /* Only used in code that is never reached: */
    unsigned int unused_format1;
    float unused_format2;
    unsigned int unused_format3, unused_place1, unused_place2, unused_place3, unused_place4,
        unused_place5, unused_place6, unused_place7, unused_header1;
    register float unused_header2, unused_header3;
    unsigned int unused_place12;
    register float unused_place13, unused_place14;
    unsigned int unused_place15, unused_place16, unused_place17, unused_place18, unused_place19,
        unused_place20, unused_place21, unused_place22, unused_place23, unused_place24,
        unused_place25, unused_place26;
    unsigned int unused_place27, unused_place28, unused_place29, unused_place30, unused_place31,
        unused_place8;
    float unused_place11;
    unsigned int unused_place9, unused_place10;
    register float one;
    unsigned int palette_bits;
    register int alpha;
    register float y;
    Texture *texture;
    float *bottom_right_u;
    register unsigned int turns;
    register float z;
    float x;
    register int tex_index;
    unsigned int *header;
    unsigned int corner_color;
    unsigned int blue;
    float width;
    unsigned int *writers;
    float *top_right_u;
    unsigned int color;
    float bottom;
    unsigned int red;
    register int tex_height;
    register float height;
    float *top_left_v;
    unsigned int i;
    float *bottom_right_v;
    register unsigned int queue_bits;
    Vertex *v;
    register unsigned int *write_place;
    float *top_right_v;
    int u_size;
    float right;
    int v_size;
    float *bottom_left_u;
    float *top_left_u;
    register char raw_alpha;
    register float bright;
    register unsigned int palette;
    register int tex_width;
    unsigned int green;
    float *bottom_left_v;

    x = sprite->x;
    y = sprite->y;
    z = sprite->z;
    width = sprite->w;
    height = sprite->h;
    tex_index = sprite->tex;
    tex_width = sprite->u;
    tex_height = sprite->v;
    turns = sprite->rotation;
    palette = sprite->palette;
    raw_alpha = sprite->alpha;
    bright = sprite->brightness;
    texture = &g_texture_table[tex_index];
    red = green = blue = bright * SC_COLOR_MAX_F;
    color = red << 16 | green << 8 | blue;
    /* Texture size fields of the header: 8, 16, 32... are 0, 1, 2...; width is 3 bits up. */
    switch (tex_width) {
    case 32:
        u_size = 16;
        break;
    case 64:
        u_size = 24;
        break;
    case 128:
        u_size = 32;
        break;
    case 256:
        u_size = 40;
        break;
    case 512:
        u_size = 48;
        break;
    default:
        debug_print_stub(g_sprite_texture_width_error_msg);
        u_size = 24;
        break;
    }
    switch (tex_height) {
    case 32:
        v_size = 2;
        break;
    case 64:
        v_size = 3;
        break;
    case 128:
        v_size = 4;
        break;
    case 256:
        v_size = 5;
        break;
    case 512:
        v_size = 6;
        break;
    default:
        debug_print_stub(g_sprite_texture_height_error_msg);
        v_size = 3;
        break;
    }
    SHC_KEEP(unused_format1, texture->format)
    SHC_KEEP(unused_format2, *(float *)texture->format)
    SHC_KEEP(unused_format3, texture->format)
    if ((writers = g_vertex_buffer_desc,
         (palette_bits = palette << 21, (alpha = (unsigned char)raw_alpha) == SC_COLOR_MAX))) {
        write_place = writers;
        if (0) { /* SHC regalloc barrier */
            alpha += raw_alpha + palette + color;
            alpha ^= palette;
        } else {
            QACR0 = QACR1 = *write_place >> 24;
            header = (unsigned int *)((*write_place & QUEUE_OFFSET) | STORE_QUEUE);
            header[0] = HEADER_OPAQUE_PALETTE;
            header[1] = DEPTH_GREATER;
            header[2] = u_size | v_size | TEXTURE_OPAQUE;
            header[3] = TEXTURE_ADDRESS(texture) | texture->format | palette_bits;
            if (0) /* SHC regalloc barrier */
                *write_place ^= texture->format;
        }
    } else {
        write_place = writers + 2;
        if (0) { /* SHC regalloc barrier */
            if (0) /* SHC regalloc barrier */
                *write_place ^= texture->format;
            SHC_KEEP(unused_place1, *write_place)
            SHC_KEEP(unused_place2, *write_place)
            SHC_KEEP(unused_place3, *write_place)
            SHC_KEEP(unused_place4, *write_place)
            SHC_KEEP(unused_place5, *write_place)
            SHC_KEEP(unused_place6, *write_place)
            alpha += (texture->format | palette_bits | (u_size | v_size)) +
                     ((*write_place & QUEUE_OFFSET) | STORE_QUEUE);
        } else {
            QACR0 = QACR1 = *write_place >> 24;
            header = (unsigned int *)((*write_place & QUEUE_OFFSET) | STORE_QUEUE);
            header[0] = HEADER_TRANSLUCENT;
            header[1] = DEPTH_GREATER;
            header[2] = u_size | v_size | TEXTURE_TRANSLUCENT;
            header[3] = TEXTURE_ADDRESS(texture) | texture->format | palette_bits;
            SHC_KEEP(unused_place7, *write_place)
        }
    }
    SHC_KEEP(unused_header1, header[0])
    SHC_KEEP(unused_header2, *(float *)&header[0])
    SHC_KEEP(unused_header3, *(float *)&header[0])
    prefetch(header);
    SHC_KEEP(unused_place8, *write_place)
    v = (Vertex *)(header + 8);
    SHC_KEEP(unused_place9, *write_place)
    SHC_KEEP(unused_place10, *write_place)
    /* Corners in strip order: top left, top right, bottom left, bottom right. */
    top_left_u = &corner_u[0];
    *top_left_u = 0.0f;
    if (0) /* SHC regalloc barrier */
        *(unsigned int *)top_left_u = *write_place;
    SHC_KEEP(unused_place11, *(float *)write_place)
    top_left_v = &corner_v[0];
    *top_left_v = 0.0f;
    one = 1.0f;
    top_right_u = &corner_u[1];
    *top_right_u = one;
    top_right_v = &corner_v[1];
    bottom_left_u = &corner_u[2];
    *top_right_v = 0.0f;
    *bottom_left_u = 0.0f;
    bottom_left_v = &corner_v[2];
    if (0) /* SHC regalloc barrier */
        *(unsigned int *)bottom_left_v = *write_place;
    *bottom_left_v = one;
    bottom_right_u = &corner_u[3];
    *bottom_right_u = one;
    bottom_right_v = &corner_v[3];
    *bottom_right_v = one;
    SHC_KEEP(unused_place12, *write_place)
    SHC_KEEP(unused_place13, *(float *)write_place)
    SHC_KEEP(unused_place14, *(float *)write_place)
    SHC_KEEP(unused_place15, *write_place)
    SHC_KEEP(unused_place16, *write_place)
    SHC_KEEP(unused_place17, *write_place)
    SHC_KEEP(unused_place18, *write_place)
    SHC_KEEP(unused_place19, *write_place)
    SHC_KEEP(unused_place20, *write_place)
    SHC_KEEP(unused_place21, *write_place)
    SHC_KEEP(unused_place22, *write_place)
    SHC_KEEP(unused_place23, *write_place)
    SHC_KEEP(unused_place24, *write_place)
    SHC_KEEP(unused_place25, *write_place)
    SHC_KEEP(unused_place26, *write_place)
    SHC_KEEP(unused_place27, *write_place)
    SHC_KEEP(unused_place28, *write_place)
    SHC_KEEP(unused_place29, *write_place)
    SHC_KEEP(unused_place30, *write_place)
    SHC_KEEP(unused_place31, *write_place)
    if (0) /* SHC regalloc barrier */
        write_place++;

    /* Turn the picture by quarter turns: move the texture places between the corners. */
    if (turns) {
        turns &= 3;
        for (i = 0; i < 4; i++) {
            old_u[i] = corner_u[i];
            old_v[i] = corner_v[i];
        }
        switch (turns) {
        case 1:
        default:
            *top_left_u = old_u[2];
            *top_left_v = old_v[2];
            *top_right_u = old_u[0];
            *top_right_v = old_v[0];
            *bottom_left_u = old_u[3];
            *bottom_left_v = old_v[3];
            *bottom_right_u = old_u[1];
            *bottom_right_v = old_v[1];
            break;
        case 2:
            *top_left_u = old_u[3];
            *top_left_v = old_v[3];
            *top_right_u = old_u[2];
            *top_right_v = old_v[2];
            *bottom_left_u = old_u[1];
            *bottom_left_v = old_v[1];
            *bottom_right_u = old_u[0];
            *bottom_right_v = old_v[0];
            break;
        case 3:
            *top_left_u = old_u[1];
            *top_left_v = old_v[1];
            *top_right_u = old_u[3];
            *top_right_v = old_v[3];
            *bottom_left_u = old_u[0];
            *bottom_left_v = old_v[0];
            *bottom_right_u = old_u[2];
            *bottom_right_v = old_v[2];
            break;
        }
    }

    /* The four corners; the last one ends the strip. */
    v[0].command = v[1].command = SC_TA_VERTEX;
    v->x = x;
    v->y = y;
    v->z = z;
    v->u = *top_left_u;
    v->v = *top_left_v;
    corner_color = color;
    corner_color |= alpha << 24;
    v->color = corner_color;
    prefetch(v);
    v++;
    right = x + width;
    v->x = right;
    v->y = y;
    v->z = z;
    v->u = *top_right_u;
    v->v = *top_right_v;
    v->color = corner_color;
    prefetch(v);
    v++;
    bottom = y + height;
    v->x = x;
    v->y = bottom;
    v->z = z;
    v->u = *bottom_left_u;
    v->v = *bottom_left_v;
    v->color = corner_color;
    prefetch(v);
    v++;
    v->x = right;
    v->y = bottom;
    v->z = z;
    v->u = *bottom_right_u;
    v->v = *bottom_right_v;
    v->color = corner_color;
    v->command = SC_TA_VERTEX_END;
    prefetch(v);
    v++;
    queue_bits = QUEUE_AREA;
    *write_place = (queue_bits & *write_place) | ((unsigned int)v & QUEUE_OFFSET);
}

typedef struct {
    float m00, m01, m02, m03, m10, m11, m12, m13, m20, m21, m22, m23, m30, m31, m32, m33;
} MtxF;

/* Scale the three axes and the position; the fourth column stays. */
void math_matrix_scale_all(MtxF *matrix, float scale)
{
    matrix->m00 *= scale;
    matrix->m10 *= scale;
    matrix->m20 *= scale;
    matrix->m01 *= scale;
    matrix->m11 *= scale;
    matrix->m21 *= scale;
    matrix->m02 *= scale;
    matrix->m12 *= scale;
    matrix->m22 *= scale;
    matrix->m30 *= scale;
    matrix->m31 *= scale;
    matrix->m32 *= scale;
}

/* Insertion sort by unsigned key.  Only returns a value for lists of one item or none. */
int math_sort_int_pairs(SortItem *items, int count, int descending)
{
    SortItem hold;
    SortItem *low, *high;
    SortItem *mark;
    SortItem *spare;
    int i, swap;

    if (count < 2)
        return 1;
    for (mark = items, i = 0, spare = &hold; i < count - 1; i++, mark++) {
        low = mark;
        high = mark + 1;
        do {
            if (descending == 0)
                swap = low->key < high->key;
            else
                swap = low->key > high->key;
            if (!swap)
                break;
            else {
                spare->key = low->key;
                spare->id = low->id;
                low->key = high->key;
                low->id = high->id;
                high->key = spare->key;
                high->id = spare->id;
                low--;
                high--;
            }
        } while (high != items);
    }
}
