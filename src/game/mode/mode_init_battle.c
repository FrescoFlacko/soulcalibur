/* @unit 8c0284c0-8c028660 -round=zero -speed */
#include "game/combat.h"

extern GameState g_match;
extern Fighter g_fighters[2];
extern System g_system;

extern Select g_battle_mode_work;
extern void option_apply_item();
extern void option_reset_item();
extern void mission_clear_effects(void);
extern void practice_clear_attack_data(void);
extern void practice_set_record_state();
extern void practice_record_menu_reset();

void mode_init_battle(Fighter *f)
{
    GameState *gs;
    Title *sel;
    int *p;

    option_apply_item(0);
    option_apply_item(4);
    option_apply_item(8);
    option_reset_item(12);
    option_reset_item(24);
    option_reset_item(25);
    if (!g_fighters[0].rounds_since_entry) {
        option_reset_item(26);
        option_reset_item(27);
        option_reset_item(28);
        option_reset_item(48);
    }
    gs = &g_match;
    gs->info_panel_enabled = 1;
    gs->ai_behavior = 0;
    g_system.replay_on = 1;
    gs->unk_011C = 0;
    mission_clear_effects();
    switch (gs->rule) {
    case 13:
        break;
    case 3:
        p = (sel = (Title *)&g_battle_mode_work)->unk_0000;
        p[0] = p[1] = 0;
        sel->unk_0008 = 0;
        break;
    case 6:
        practice_clear_attack_data();
        practice_set_record_state(0);
        practice_record_menu_reset(0);
        gs->round_seconds = -1;
        gs->solo_rounds = 9999;
        gs->info_panel_enabled = 2;
        break;
    case 4:
    case 5:
        gs->attack_guard_point_enabled = 1;
        gs->round_seconds = 40;
        break;
    case 2:
        gs->attack_guard_point_enabled = 1;
        gs->round_seconds = 40;
        break;
    case 12:
        f->control_type = 0;
        break;
    case 7:
        f->round_wins = f->opponent->round_wins = 0;
        f->rounds_since_entry = f->opponent->rounds_since_entry = 0;
        break;
    case 8:
        g_system.replay_on = 0;
        break;
    }
}

int mode_locks_loser_side(int n)
{
    switch (n) {
    case 1:
    case 7:
        return 1;
    default:
        return 0;
    }
}
