/* @unit 8c042a00-8c042ba0 @fill NOP:00 -round=zero -speed */
#include "game/fighter.h"

extern Model g_fighter_models[2];
extern Pvr g_render_state;

void model_set_tint_yuv(int id, float r, float g, float b)
{
    Model *m = &g_fighter_models[id];
    int y, u, v;

    y = r * 0.299f + g * 0.587f + b * 0.114f;
    u = b * 0.5f - r * 0.1687f - g * 0.3313f + 128.0f;
    v = r * 0.5f - g * 0.4187f - b * 0.0813f + 128.0f;
    if (y < 0)
        y = 0;
    else if (y > 255)
        y = 255;
    if (u < 0)
        u = 0;
    else if (u > 255)
        u = 255;
    if (v < 0)
        v = 0;
    else if (v > 255)
        v = 255;
    m->tint_y_copy = y;
    m->tint_y = y;
    m->tint_u = u;
    m->tint_v = v;
}

void *stage_get_texture(int i)
{
    Pvr *pvr = &g_render_state;

    if (pvr->scene == 0 || i >= pvr->texture_count)
        return 0;
    return &pvr->tex[i];
}

void render_clear_scene(void)
{
    Pvr *pvr = &g_render_state;
    Model *m = g_fighter_models;
    int i;

    pvr->scene = 0;
    pvr->stage_draw_mask = 0;
    pvr->unk_002C = 0;
    pvr->ring_edge_count = 0;
    pvr->position_list = 0;
    pvr->position_count = 0;
    pvr->model_list = 0;
    pvr->texture_count = 0;
    for (i = 0; i < 2; i++, m++) {
        m->unk_026C = 0;
        m->unk_0004 = 0;
        m->unk_0010 = 0;
        m->weapon_shadow_mode.b_019B = 0;
        m->weapon_draw_mode.b_019A = 0;
        m->unk_0000 = 0;
        m->bone = 0;
        m->body_shadow_mode.b_0199 = 0;
        m->body_draw_mode.b_0198 = 0;
        m->unk_0008 = 0;
        m->unk_0014 = 0;
        m->shadow_part_count = 0;
        m->weapon_part_count = 0;
        m->body_part_count = 0;
    }
}
