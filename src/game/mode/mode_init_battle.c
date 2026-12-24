/* @unit 8c0284c0-8c028660 -round=zero -speed */
/* Resets the match state for a new game of the chosen rule. */
#include "game/combat.h"
#include "game/sc_gameplay_defs.h"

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

#define ENDLESS_ROUNDS 9999
#define SHORT_ROUND_SECONDS 40

/* Resets the match for a new game of the chosen rule: options, helper displays, and the round time and number of
 * rounds that the rule needs. */
void mode_init_battle(Fighter *player)
{
    GameState *match;
    Title *versus;
    int *wins;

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
    match = &g_match;
    match->info_panel_enabled = 1;
    match->ai_behavior = SC_DUMMY_OFF;
    g_system.replay_on = 1;
    match->unk_011C = 0;
    mission_clear_effects();
    switch (match->rule) {
    case SC_RULE_CHARACTER_PROFILES:
        break;
    case SC_RULE_VERSUS:
        wins = (versus = (Title *)&g_battle_mode_work)->unk_0000;
        wins[0] = wins[1] = 0;
        versus->unk_0008 = 0;
        break;
    case SC_RULE_PRACTICE:
        practice_clear_attack_data();
        practice_set_record_state(0);
        practice_record_menu_reset(0);
        match->round_seconds = -1;
        match->solo_rounds = ENDLESS_ROUNDS;
        match->info_panel_enabled = 2;
        break;
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
        match->attack_guard_point_enabled = 1;
        match->round_seconds = SHORT_ROUND_SECONDS;
        break;
    case SC_RULE_TIME_ATTACK:
        match->attack_guard_point_enabled = 1;
        match->round_seconds = SHORT_ROUND_SECONDS;
        break;
    case SC_RULE_BATTLE_THEATER:
        player->control_type = SC_CONTROL_HUMAN;
        break;
    case SC_RULE_TEAM_BATTLE:
        player->round_wins = player->opponent->round_wins = 0;
        player->rounds_since_entry = player->opponent->rounds_since_entry = 0;
        break;
    case SC_RULE_MISSION:
        g_system.replay_on = 0;
        break;
    }
}

int mode_locks_loser_side(int rule)
{
    switch (rule) {
    case 1:
    case SC_RULE_TEAM_BATTLE:
        return 1;
    default:
        return 0;
    }
}
