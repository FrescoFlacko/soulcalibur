/* @unit 8c028660-8c028980 -round=zero -speed */
#include "game/battle.h"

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

void mode_setup_next_opponent(void)
{
    GameState *gs = &g_match;
    Fighter *f = gs->cpu_fighter;
    Fighter *enemy = f->opponent;
    Fighter *g;
    int i, last, n, j;
    int no = gs->stage_number;

    switch (gs->rule) {
        case 2:
        case 1:

            if (gs->is_versus == 0) {
                if (g_fighters[0].rounds_since_entry == 0 && g_fighters[1].rounds_since_entry == 0 && g_consecutive_win_count > 0) {
                    i = 0;
                    if (no > 0) {
                        do {
                            f->character.i_5C30 = opponent_select_next(enemy, i);
                            i++;
                        } while (i < gs->stage_number);
                    }
                }
                f->character.i_5C30 = opponent_select_next(enemy, gs->stage_number);
                f->costume = costume_pick_random(f);
                if (f->character.i_5C30 == 19 && (enemy->character.i_5C30 != 19 || enemy->costume != 2))
                    f->costume = 2;
                f->weapon_variant = costume_get_weapon_variant(f);
            }

            break;
        case 7:

            g = g_fighters;
    if (0) { last = g->character.i_5C30; } /* SHC regalloc barrier */
            for (j = 0; j < 2; j++, g++) {
                n = g->opponent->round_wins;
                last = g->character.i_5C30;
                g->character.i_5C30 = g_battle_mode_work.move[j][n];
                g->costume = g_battle_mode_work.kind[j][n];
                g->weapon_variant = g_battle_mode_work.level[j][n];
                if (last != g->character.i_5C30)
                    g_system.skin_override[j] = 0;
            }

            break;
        case 4:
        case 5:
            if (no == 0)
                gs->stage_id = stage_pick_random(0);

            if ((f->character.i_5C30 = survival_get_boss()) == 0)
                f->character.i_5C30 = character_pick_random(f, 0x7000);
            else {
                fighter_clear_character_history(f);
                last = gs->stage_id;
                while (last == gs->stage_id)
                    gs->stage_id = stage_pick_random(0);
            }

            f->costume = costume_pick_random(f);

            f->weapon_variant = costume_get_weapon_variant(f);

            game_time_set((GameTime *)&gs->total_time, 0, 0, 0), game_time_set((GameTime *)gs->saved_total_time, 0, 0, 0);

            break;
        case 8:
            mission_set_player_member(gs->player_fighter);

            mission_set_enemy_member(gs->cpu_fighter);
            break;
        case 9:
            if (gs->is_versus == 0) {
                f->character.i_5C30 = enemy->character.i_5C30;
                f->costume = costume_pick_random(f);
                f->weapon_variant = costume_get_weapon_variant(f);
            }
            break;
    }
    inferno_light_detect();
}

