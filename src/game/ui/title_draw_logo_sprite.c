/* @unit 8c068240-8c068480 -round=zero -speed */
/* Draws a part of the title logo. */
#include "game/sh4_math.h"
#include "game/sc_ui_defs.h"

#define QACR0 (*(unsigned *)0xFF000038)
#define QACR1 (*(unsigned *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    unsigned cmd, isp, tsp, tex, col, pad[3];
} Header;

typedef struct {
    unsigned cmd;
    float x0, y0, z0;
    float x1, y1, z1;
    float x2, y2, z2;
    float x3, y3;
    unsigned pad;
    unsigned uv0, uv1, uv2;
} Sprite;

extern unsigned *g_vertex_buffer_desc;
extern unsigned g_title_logo_texture_word;
extern Vec4 g_title_logo_sprite_rects[2];
extern unsigned render_pack_uv16(float, float);

/* Draws a part of the title logo as a sprite of the given size: the main part, or with a negative size the part
 * next to it. The low byte of blend is the palette, 0 for the usual one.
 *
 * At its normal size and fully opaque it goes into the punch-through list, otherwise into the translucent one; it
 * is filtered only when it is scaled. */
void title_draw_logo_sprite(float x, float y, float z, float size, unsigned color, unsigned blend)
{
    unsigned palette, filter, *list;
    Header *header;
    Sprite *sprite;
    Vec4 *shape;
    int list_no;
    float offset, half_width, half_height, left, right, top, bottom;

    if (size == 0.0f || size == -0.0f)
        return;
    palette = blend & 0xff;
    blend &= ~0xff;
    if (!palette)
        palette = 15;
    if (!blend)
        blend = SC_BLEND_ALPHA;
    if (color >> 24 == 255 && size == 1.0f) {
        blend = SC_BLEND_ALPHA;
        list_no = 4;
    } else {
        list_no = 2;
    }
    list = g_vertex_buffer_desc + list_no;
    for (;;) {
        break;
    }
    for (;;) {
        break;
    }
    filter = (size == 1.0f || size == -1.0f) ? 0 : 0x2000;
    QACR0 = QACR1 = *list >> 24;
    header = (Header *)((*list & QUEUE_OFFSET) | STORE_QUEUE);
    /* The header, written through the store queue. */
    header->cmd = SC_PCW_SPRITE;
    header->isp = 0xea400000;
    header->tsp = blend | filter | 0x9180f6;
    header->tex = g_title_logo_texture_word | palette << 21;
    header->col = color;
    header->pad[0] = 0;
    prefetch(header);
    header++;
    sprite = (Sprite *)header;
    /* Which part of the texture. */
    if (size < 0.0f) {
        shape = &g_title_logo_sprite_rects[1];
        size = -size;
        sprite->uv0 = render_pack_uv16(0.0f, 0.09375f);
        sprite->uv1 = render_pack_uv16(0.36328125f, 0.09375f);
        sprite->uv2 = render_pack_uv16(0.36328125f, 0.14453125f);
    } else {
        shape = g_title_logo_sprite_rects;
        sprite->uv0 = render_pack_uv16(0.0f, 0.0f);
        sprite->uv1 = render_pack_uv16(0.62890625f, 0.0f);
        if (0) { /* SHC regalloc barrier */
            render_pack_uv16(0.0f, 0.0f);
            render_pack_uv16(0.0f, 0.0f);
            render_pack_uv16(10.25f, 50.75f);
            render_pack_uv16(11.25f, 51.75f);
            render_pack_uv16(12.25f, 52.75f);
            render_pack_uv16(13.25f, 53.75f);
            render_pack_uv16(14.25f, 54.75f);
            render_pack_uv16(15.25f, 55.75f);
            render_pack_uv16(16.25f, 56.75f);
            render_pack_uv16(17.25f, 57.75f);
            render_pack_uv16(18.25f, 58.75f);
            render_pack_uv16(19.25f, 59.75f);
            render_pack_uv16(20.25f, 60.75f);
            render_pack_uv16(21.25f, 61.75f);
            render_pack_uv16(22.25f, 62.75f);
            render_pack_uv16(23.25f, 63.75f);
            render_pack_uv16(24.25f, 64.75f);
            render_pack_uv16(25.25f, 65.75f);
            render_pack_uv16(26.25f, 66.75f);
            render_pack_uv16(27.25f, 67.75f);
            render_pack_uv16(28.25f, 68.75f);
            render_pack_uv16(29.25f, 69.75f);
            render_pack_uv16(30.25f, 70.75f);
            render_pack_uv16(31.25f, 71.75f);
            render_pack_uv16(32.25f, 72.75f);
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)list;
            *(void **)shape = (void *)shape;
            *(void **)shape = (void *)shape;
        }
        sprite->uv2 = render_pack_uv16(0.62890625f, 0.0859375f);
    }
    size *= 0.5f;
    offset = shape->z * size;
    half_width = shape->x * size;
    x += offset;
    half_height = shape->y * size;
    right = x + half_width;
    left = x - half_width;
    bottom = y + half_height;
    top = y - half_height;
    sprite->cmd = SC_TA_VERTEX_END;
    sprite->z0 = sprite->z1 = sprite->z2 = z;
    if (0)
        *(float *)4000 = left; /* SHC regalloc barrier */
    sprite->x0 = sprite->x3 = left;
    sprite->x1 = sprite->x2 = right;
    sprite->y0 = sprite->y1 = top;
    sprite->y2 = sprite->y3 = bottom;
    prefetch(sprite);
    prefetch((unsigned *)sprite + 8);
    sprite++;
    {
        unsigned rest = QUEUE_AREA;
        rest &= *list;
        rest |= (unsigned)sprite & QUEUE_OFFSET;
        *list = rest;
    }
}
