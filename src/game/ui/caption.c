/* @unit 8c01df60-8c01e340 -round=zero -speed */
#include "game/battle.h"

extern Slot g_caption_slots[32];
extern Font g_text_layout;
extern int g_system_play_points;
extern char k_fmt_caption_text[];
extern void strcpy(char *dst, char *src);
extern void text_printf(char *fmt, ...);
extern int mission_count_final_clears(void);
extern int mission_any_cleared(void);
extern GameState g_match;
extern Fighter g_fighters[2];
extern void face_reset_all(void);
extern void replay_reset(void);
extern void fighter_reset_run_buildup();
extern void fighter_reset_action_state();
extern void weapon_reset_form();
extern void input_history_clear();
extern void fighter_clear_velocity();
extern void pose_overlay_clear();

void caption_clear_all(void)
{
    Slot *p = g_caption_slots;
    int i;

    for (i = 0; i < 32; i++, p++) {
        p->state = 0;
        p->alpha = 0.0f;
    }
}

void caption_clear_from(int n)
{
    int i;
    Slot *p = &g_caption_slots[n];

    for (i = n; i < 32; i++, p++) {
        p->state = 0;
        p->alpha = 0.0f;
    }
}

void caption_set(char *text, int n, int color, float alpha)
{
    Slot *p = &g_caption_slots[n];

    p->state = 1;
    p->alpha = 0.0f;
    p->color = color & 0xffffff;
    p->target_alpha = alpha;
    strcpy(p->text, text);
}

void caption_set_color(int n, int color)
{
    Slot *v0;
    v0 = g_caption_slots + n;
    (*v0).color = color & 0xffffff;
}

void caption_show_at(int n, float x, float y)
{
    Slot *p = &g_caption_slots[n];

    p->state = 2;
    p->x = x;
    p->y = y;
}

void caption_update_all(void)
{
    float v0;
    Slot *p = &g_caption_slots[1];
    int i;
    for (i = 1; i < 32; i++, p++) {
        float step = 0.05f;
        switch (p->state) {
            case 0:
                goto next;
            case 2:
                p->alpha += step;
                p->alpha = (p->alpha > 1.0f) ? (1.0f) : (p->alpha);
                p->state = 1;
                break;
            case 1:
                p->alpha -= step;
                if (p->alpha < 0.0f) {
                v0 = 0.0f;
                p->alpha = v0;
                p->state = 0;
            }
                break;
        }
        if (p->alpha > 0.0f)
            text_printf(k_fmt_caption_text, 1, 2000.00013f, p->x, p->y, p->color | (((int) (p->alpha * 255.0f)) << 24), p->text, 0);
        next:
        ;
    }
}

float font_get_centered_x(int n, float x)
{
    Font *font = &g_text_layout;

    return x - (float)font->glyph[n - 1].right_edge * font->scale * 0.5f;
}

void reward_set_play_points(int n)
{
    int k;

    switch (mission_count_final_clears()) {
    case 2:
        k = 50;
        break;
    case 1:
        k = 20;
        break;
    case 0:
        if (mission_any_cleared())
            k = 10;
        else
            k = 0;
        break;
    }
    g_system_play_points = n * k;
}

#pragma inline(reset)
static void reset(Fighter *f)
{
    fighter_reset_run_buildup(f);
    f->pending_damage = f->damage = f->down_time = f->pending_down_time = f->down_power = f->stun_time = f->unk_7E44 = f->stun_power = f->contact_blend = f->contact_blend_step = f->contact_decay_time = f->last_pos.w = f->continue_motion = f->turn_pending = f->landed = f->hold_distance_on = f->script_counter = 0;
    f->track_scale = f->trackability = 1.0f;
    f->reaction_move = -1;
    f->guard_impact_move = -1;
    f->form = 0;
    f->eight_way_run_state = 0;
    f->input_enabled = 1;
    f->whip_extended = 0;
    f->attack_phase = 0;
    f->throw_role = 0;
    f->guard = 0;
    f->reaction = 0;
    f->weapon_morph = 0.0f;
    fighter_reset_action_state(f);
    weapon_reset_form(f);
    input_history_clear(f, 0);
    fighter_clear_velocity(f);
    pose_overlay_clear(f);
}

void battle_reset_fighters(void)
{
    int i;
    GameState *gs;

    face_reset_all();
    gs = &g_match;
    g_fighters[0].defeat_kind = g_fighters[1].defeat_kind = 0;
    gs->inferno_forced = gs->round_result = 0;
    replay_reset();
    for (i = 0; i < 2; i++)
        reset(&g_fighters[i]);
}
