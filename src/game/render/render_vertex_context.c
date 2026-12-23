/* @unit 8c063100-8c0631c0 -round=zero -speed */

#include "game/sh4_math.h"

extern void kmGetCurrentScanline(int *);

void render_wait_scanline(int line)
{
    int now;
    if (line >= -37 && line <= 487) {
        line += 38;
        do {
            kmGetCurrentScanline(&now);
            now += 38;
        } while (now < line);
    }
}

typedef struct {
    unsigned select;
    void *strip;
    int list_type, color_type;
    int uv_format, depth_mode, culling_mode, reserved;
    int shading_mode, select_modifier, z_write_disable, src_blend;
    int dst_blend, src_select, dst_select, fog_mode;
    int use_specular, use_alpha, ignore_texture_alpha, clamp_uv;
    int flip_uv, filter_mode, super_sample, mipmap_adjust;
    int texture_shading_mode, color_clamp, palette_bank;
    void *texture;
    float offset_color_alpha;
} VertexContext;
extern int kmProcessVertexRenderState(VertexContext *);

/* Fills in a vertex context with the usual render state. */
void render_init_vertex_context(VertexContext *c, void *strip, int a, int b, int d, void *texture)
{
    c->select = 0x3f3dfff;
    c->strip = strip;
    c->list_type = a;
    c->color_type = b;
    c->use_specular = 0;
    c->uv_format = 1;
    c->depth_mode = 4;
    c->culling_mode = 0;
    c->reserved = 0;
    c->shading_mode = d;
    c->select_modifier = 0;
    c->z_write_disable = 0;
    c->src_blend = 1;
    c->dst_blend = 1;
    c->src_select = 0;
    c->dst_select = 0;
    c->fog_mode = 2;
    c->use_alpha = 1;
    c->ignore_texture_alpha = 0;
    c->flip_uv = 0;
    c->clamp_uv = 3;
    c->filter_mode = 2;
    c->super_sample = 0;
    c->mipmap_adjust = 4;
    c->texture_shading_mode = 3;
    c->texture = texture;
    c->color_clamp = 0;
    c->palette_bank = 0;
    c->offset_color_alpha = 1.0f;
    kmProcessVertexRenderState(c);
}
