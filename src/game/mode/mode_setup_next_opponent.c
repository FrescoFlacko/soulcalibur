/* @unit 8c028660-8c028980 -round=zero -speed */
/* Chooses the opponent and stage of the next match. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

extern GameState g_match;
extern MoveTable g_battle_mode_work;
extern System g_system;
extern Fighter g_fighters[];
extern int g_consecutive_win_count;
extern int opponent_select_next(Fighter *f, int n);
extern int costume_pick_random(Fighter *f);
extern int costume_get_weapon_variant(Fighter *f);
extern int stage_pick_random(int n);
extern int survival_get_boss(void);
extern int character_pick_random(Fighter *f, int flags);
extern int fighter_clear_character_history(Fighter *f);
extern int game_time_set(GameTime *t, int m, int s, int c);
extern void mission_set_player_member(Fighter *f);
extern void mission_set_enemy_member(Fighter *f);
extern void inferno_light_detect(void);

/* Sets the opponent and the stage of the next match, by the rule of the game: the ladder of arcade and time attack,
 * the next member of a team, a random or boss character in survival, or the teams of a mission. */
void mode_setup_next_opponent(void)
{
    GameState *game = &g_match;
    Fighter *cpu = game->cpu_fighter;
    Fighter *enemy = cpu->opponent;
    Fighter *fighter;
    int step, last, losses, side;
    int match_no = game->stage_number;

    switch (game->rule) {
    case SC_RULE_TIME_ATTACK:
    case SC_RULE_ARCADE:

        if (game->is_versus == 0) {
            if (g_fighters[0].rounds_since_entry == 0 && g_fighters[1].rounds_since_entry == 0 &&
                g_consecutive_win_count > 0) {
                step = 0;
                if (match_no > 0) {
                    do {
                        cpu->character.i_5C30 = opponent_select_next(enemy, step);
                        step++;
                    } while (step < game->stage_number);
                }
            }
            cpu->character.i_5C30 = opponent_select_next(enemy, game->stage_number);
            cpu->costume = costume_pick_random(cpu);
            if (cpu->character.i_5C30 == SC_CHAR_INFERNO &&
                (enemy->character.i_5C30 != SC_CHAR_INFERNO || enemy->costume != 2))
                cpu->costume = 2;
            cpu->weapon_variant = costume_get_weapon_variant(cpu);
        }

        break;
    case SC_RULE_TEAM_BATTLE:

        fighter = g_fighters;
        if (0) {
            last = fighter->character.i_5C30;
        } /* SHC regalloc barrier */
        for (side = 0; side < 2; side++, fighter++) {
            losses = fighter->opponent->round_wins;
            last = fighter->character.i_5C30;
            fighter->character.i_5C30 = g_battle_mode_work.move[side][losses];
            fighter->costume = g_battle_mode_work.kind[side][losses];
            fighter->weapon_variant = g_battle_mode_work.level[side][losses];
            if (last != fighter->character.i_5C30)
                g_system.skin_override[side] = 0;
        }

        break;
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
        if (match_no == 0)
            game->stage_id = stage_pick_random(0);

        if ((cpu->character.i_5C30 = survival_get_boss()) == 0)
            cpu->character.i_5C30 = character_pick_random(cpu, 0x7000);
        else {
            fighter_clear_character_history(cpu);
            last = game->stage_id;
            while (last == game->stage_id)
                game->stage_id = stage_pick_random(0);
        }

        cpu->costume = costume_pick_random(cpu);

        cpu->weapon_variant = costume_get_weapon_variant(cpu);

        game_time_set((GameTime *)&game->total_time, 0, 0, 0),
            game_time_set((GameTime *)game->saved_total_time, 0, 0, 0);

        break;
    case SC_RULE_MISSION:
        mission_set_player_member(game->player_fighter);

        mission_set_enemy_member(game->cpu_fighter);
        break;
    case SC_RULE_MOTION_MONITOR:
        if (game->is_versus == 0) {
            cpu->character.i_5C30 = enemy->character.i_5C30;
            cpu->costume = costume_pick_random(cpu);
            cpu->weapon_variant = costume_get_weapon_variant(cpu);
        }
        break;
    }
    inferno_light_detect();
}
