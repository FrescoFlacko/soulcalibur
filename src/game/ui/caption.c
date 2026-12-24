/* @unit 8c01df60-8c01e340 -round=zero -speed */
/* Captions: text at a place on the screen for a set time.  Also gets both fighters ready for a
   round. */
#include "game/battle.h"
#include "game/sc_ui_defs.h"

#define CAPTION_FREE 0 /* slot->state */
#define CAPTION_FADES_OUT 1
#define CAPTION_FADES_IN 2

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
    Slot *slot = g_caption_slots;
    int i;

    for (i = 0; i < 32; i++, slot++) {
        slot->state = CAPTION_FREE;
        slot->alpha = 0.0f;
    }
}

void caption_clear_from(int first)
{
    int i;
    Slot *slot = &g_caption_slots[first];

    for (i = first; i < 32; i++, slot++) {
        slot->state = CAPTION_FREE;
        slot->alpha = 0.0f;
    }
}

void caption_set(char *text, int index, int color, float alpha)
{
    Slot *slot = &g_caption_slots[index];

    slot->state = CAPTION_FADES_OUT;
    slot->alpha = 0.0f;
    slot->color = color & 0xffffff;
    slot->target_alpha = alpha;
    strcpy(slot->text, text);
}

void caption_set_color(int index, int color)
{
    Slot *slot;
    slot = g_caption_slots + index;
    (*slot).color = color & 0xffffff;
}

void caption_show_at(int index, float x, float y)
{
    Slot *slot = &g_caption_slots[index];

    slot->state = CAPTION_FADES_IN;
    slot->x = x;
    slot->y = y;
}

void caption_update_all(void)
{
    float no_alpha;
    Slot *slot = &g_caption_slots[1];
    int i;
    for (i = 1; i < 32; i++, slot++) {
        float step = 0.05f;
        switch (slot->state) {
        case CAPTION_FREE:
            goto next;
        case CAPTION_FADES_IN:
            slot->alpha += step;
            slot->alpha = (slot->alpha > 1.0f) ? (1.0f) : (slot->alpha);
            slot->state = CAPTION_FADES_OUT;
            break;
        case CAPTION_FADES_OUT:
            slot->alpha -= step;
            if (slot->alpha < 0.0f) {
                no_alpha = 0.0f;
                slot->alpha = no_alpha;
                slot->state = CAPTION_FREE;
            }
            break;
        }
        if (slot->alpha > 0.0f)
            text_printf(k_fmt_caption_text, 1, 2000.00013f, slot->x, slot->y,
                        slot->color | (((int)(slot->alpha * SC_COLOR_MAX_F)) << 24), slot->text, 0);
    next:;
    }
}

float font_get_centered_x(int glyph, float x)
{
    Font *font = &g_text_layout;

    return x - (float)font->glyph[glyph - 1].right_edge * font->scale * 0.5f;
}

void reward_set_play_points(int points)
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
    g_system_play_points = points * k;
}

#pragma inline(reset)
static void reset(Fighter *fighter)
{
    fighter_reset_run_buildup(fighter);
    fighter->pending_damage = fighter->damage = fighter->down_time = fighter->pending_down_time =
        fighter->down_power = fighter->stun_time = fighter->unk_7E44 = fighter->stun_power =
            fighter->contact_blend = fighter->contact_blend_step = fighter->contact_decay_time =
                fighter->last_pos.w = fighter->continue_motion = fighter->turn_pending =
                    fighter->landed = fighter->hold_distance_on = fighter->script_counter = 0;
    fighter->track_scale = fighter->trackability = 1.0f;
    fighter->reaction_move = -1;
    fighter->guard_impact_move = -1;
    fighter->form = 0;
    fighter->eight_way_run_state = 0;
    fighter->input_enabled = 1;
    fighter->whip_extended = 0;
    fighter->attack_phase = SC_ATTACK_IDLE;
    fighter->throw_role = SC_THROW_NONE;
    fighter->guard = 0;
    fighter->reaction = SC_REACTION_NONE;
    fighter->weapon_morph = 0.0f;
    fighter_reset_action_state(fighter);
    weapon_reset_form(fighter);
    input_history_clear(fighter, 0);
    fighter_clear_velocity(fighter);
    pose_overlay_clear(fighter);
}

void battle_reset_fighters(void)
{
    int i;
    GameState *game;

    face_reset_all();
    game = &g_match;
    g_fighters[0].defeat_kind = g_fighters[1].defeat_kind = SC_DEFEAT_NONE;
    game->inferno_forced = game->round_result = SC_RESULT_NONE;
    replay_reset();
    for (i = 0; i < 2; i++)
        reset(&g_fighters[i]);
}
