/* @unit 8c068240-8c068480 -round=zero -speed */
#include "game/sh4_math.h"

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

void title_draw_logo_sprite(float x, float y, float z, float size, unsigned color, unsigned blend)
{
    unsigned level, filter, *list;
    Header *h;
    Sprite *v;
    Vec4 *shape;
    int n;
    float dx, w, hgt, x1, x2, y1, y2;

    if (size == 0.0f || size == -0.0f) return;
    level = blend & 0xff;
    blend &= ~0xff;
    if (!level) level = 15;
    if (!blend) blend = 0x94000000;
    if (color >> 24 == 255 && size == 1.0f) {
        blend = 0x94000000;
        n = 4;
    } else {
        n = 2;
    }
    list = g_vertex_buffer_desc + n;
    for (;;) { break; } for (;;) { break; }
    filter = (size == 1.0f || size == -1.0f) ? 0 : 0x2000;
    *(unsigned *)0xff000038 = *(unsigned *)0xff00003c = *list >> 24;
    h = (Header *)((*list & 0x3ffffff) | 0xe0000000);
    h->cmd = 0xa0800009;
    h->isp = 0xea400000;
    h->tsp = blend | filter | 0x9180f6;
    h->tex = g_title_logo_texture_word | level << 21;
    h->col = color;
    h->pad[0] = 0;
    prefetch(h);
    h++;
    v = (Sprite *)h;
    if (size < 0.0f) {
        shape = &g_title_logo_sprite_rects[1];
        size = -size;
        v->uv0 = render_pack_uv16(0.0f, 0.09375f);
        v->uv1 = render_pack_uv16(0.36328125f, 0.09375f);
        v->uv2 = render_pack_uv16(0.36328125f, 0.14453125f);
    } else {
        shape = g_title_logo_sprite_rects;
        v->uv0 = render_pack_uv16(0.0f, 0.0f);
        v->uv1 = render_pack_uv16(0.62890625f, 0.0f);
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
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)list;
            *(void**)shape = (void*)shape;
            *(void**)shape = (void*)shape;
        }
        v->uv2 = render_pack_uv16(0.62890625f, 0.0859375f);
    }
    size *= 0.5f;
    dx = shape->z * size;
    w = shape->x * size;
    x += dx;
    hgt = shape->y * size;
    x2 = x + w;
    x1 = x - w;
    y2 = y + hgt;
    y1 = y - hgt;
    v->cmd = 0xf0000000;
    v->z0 = v->z1 = v->z2 = z;
    if (0) *(float*)4000 = x1; /* SHC regalloc barrier */
    v->x0 = v->x3 = x1;
    v->x1 = v->x2 = x2;
    v->y0 = v->y1 = y1;
    v->y2 = v->y3 = y2;
    prefetch(v);
    prefetch((unsigned *)v + 8);
    v++;
    { unsigned rest = 0xfc000000; rest &= *list; rest |= (unsigned)v & 0x3ffffff; *list = rest; }
}
