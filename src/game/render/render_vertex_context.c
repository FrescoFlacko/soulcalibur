/* @unit 8c063100-8c0631c0 -round=zero -speed */
/* The usual render state of the Kamui library, and a wait for a scan line. */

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
void render_init_vertex_context(VertexContext *context, void *strip, int list_type, int color_type,
                                int shading_mode, void *texture)
{
    context->select = 0x3f3dfff;
    context->strip = strip;
    context->list_type = list_type;
    context->color_type = color_type;
    context->use_specular = 0;
    context->uv_format = 1;
    context->depth_mode = 4;
    context->culling_mode = 0;
    context->reserved = 0;
    context->shading_mode = shading_mode;
    context->select_modifier = 0;
    context->z_write_disable = 0;
    context->src_blend = 1;
    context->dst_blend = 1;
    context->src_select = 0;
    context->dst_select = 0;
    context->fog_mode = 2;
    context->use_alpha = 1;
    context->ignore_texture_alpha = 0;
    context->flip_uv = 0;
    context->clamp_uv = 3;
    context->filter_mode = 2;
    context->super_sample = 0;
    context->mipmap_adjust = 4;
    context->texture_shading_mode = 3;
    context->texture = texture;
    context->color_clamp = 0;
    context->palette_bank = 0;
    context->offset_color_alpha = 1.0f;
    kmProcessVertexRenderState(context);
}
