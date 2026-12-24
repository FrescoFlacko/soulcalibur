/* @unit 8c042a00-8c042ba0 @fill NOP:00 -round=zero -speed */
/* The tint of a model, access to stage textures, and clearing the scene. */
#include "game/fighter.h"

extern Model g_fighter_models[2];
extern Pvr g_render_state;

void model_set_tint_yuv(int id, float red, float green, float blue)
{
    Model *model = &g_fighter_models[id];
    int y, u, v;

    y = red * 0.299f + green * 0.587f + blue * 0.114f;
    u = blue * 0.5f - red * 0.1687f - green * 0.3313f + 128.0f;
    v = red * 0.5f - green * 0.4187f - blue * 0.0813f + 128.0f;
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
    model->tint_y_copy = y;
    model->tint_y = y;
    model->tint_u = u;
    model->tint_v = v;
}

void *stage_get_texture(int i)
{
    Pvr *render_state = &g_render_state;

    if (render_state->scene == 0 || i >= render_state->texture_count)
        return 0;
    return &render_state->tex[i];
}

void render_clear_scene(void)
{
    Pvr *render_state = &g_render_state;
    Model *model = g_fighter_models;
    int i;

    render_state->scene = 0;
    render_state->stage_draw_mask = 0;
    render_state->unk_002C = 0;
    render_state->ring_edge_count = 0;
    render_state->position_list = 0;
    render_state->position_count = 0;
    render_state->model_list = 0;
    render_state->texture_count = 0;
    for (i = 0; i < 2; i++, model++) {
        model->unk_026C = 0;
        model->unk_0004 = 0;
        model->unk_0010 = 0;
        model->weapon_shadow_mode.b_019B = 0;
        model->weapon_draw_mode.b_019A = 0;
        model->unk_0000 = 0;
        model->bone = 0;
        model->body_shadow_mode.b_0199 = 0;
        model->body_draw_mode.b_0198 = 0;
        model->unk_0008 = 0;
        model->unk_0014 = 0;
        model->shadow_part_count = 0;
        model->weapon_part_count = 0;
        model->body_part_count = 0;
    }
}
