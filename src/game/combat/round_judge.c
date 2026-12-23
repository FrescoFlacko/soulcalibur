/* @unit 8c0227c0-8c0233c0 @fill NOP:00 -round=zero -speed */
#include "game/battle.h"
extern GameState g_match;
extern int g_system_active_fighters;
extern Fighter g_fighters[2];
extern int g_system_demo_kind, g_system_pause_allowed, g_match_sudden_death;
typedef union {
    struct { int wins[2]; int draws; } vs;
    struct { int id, sub; int foe[8]; int foe_sub[8]; int count; int rounds[8]; int foe_rounds[8]; int fight_time[8][3]; int total_time[3]; } log;
    struct { int id, sub; int beat[8]; } run;
    struct { char pad[0xD0]; int foe[2][8]; int mark[2][8]; char pad_150[8]; int count[2]; } team;
} Record;
typedef struct { int v; } Cell;
extern Record g_battle_mode_work;
extern int mission_judge(int n);
extern void round_set_scene(int n);
extern void fighter_add_round_wins(Fighter *f, int n);
extern void fighter_clear_win_streak(Fighter *f);
extern void fighter_push_win_streak(Fighter *f);
extern void save_add_character_draw(int n);
extern void save_add_character_win(int n);
extern void save_add_character_loss(int n);
extern void continue_start(Fighter *f);
extern int mode_locks_loser_side(int n);
extern void hud_life_chips_reset_all(void);
extern void game_time_remove_whole_part(void *p);
extern void fighter_latch_incoming_attack(Fighter *f);
extern void fighter_check_guard_impact(Fighter *f);
extern void fighter_resolve_hit(Fighter *f);

void fighter_check_incoming_hit(Fighter *f)
{
    GameState *gs;
    if (f->active == 0)
        return;
    gs = &g_match;
    if (gs->paused || gs->scene == 23)
        return;
    if (f->contact_blend_on && g_system_active_fighters >= 2) {
        float v = f->contact_blend_step;
        if (0) v = 1.0f; /* SHC regalloc barrier */
        if (f->unk_00A4) {
            float w = -f->contact_blend + 1.0f; float b; float k = 0.03125f;
            int n = 16 - f->contact_free_time;
            b = (w = w * w, w) * (float)((n < 0 ? 0 : n) / 16) * k; v += b * w;
            v = v > k ? k : v;
            f->contact_decay_time = f->contact_free_time = 0;
            f->contact_free_time = 0;
        } else {
            if (v > 0.01f)
                v *= 0.75f;
            else if (f->contact_decay_time++ > 16) {
                v -= 0.0001220703125f;
                v = -0.0625f > v ? -0.0625f : v;
            }
            f->contact_free_time++;
        }
        f->contact_blend += v;
        f->contact_blend = 1.0f > f->contact_blend ? f->contact_blend : 1.0f;
        f->contact_blend = f->contact_blend > 0.0f ? f->contact_blend : 0.0f;
        f->contact_blend_step = v;
        f->blend_motion_id = f->contact_blend_motion;
        f->blend_rate = f->contact_blend;
    } else {
        f->blend_motion_id = 0;
        f->blend_rate = 0.0f;
        f->contact_free_time++;
    }
    fighter_latch_incoming_attack(f);
    fighter_check_guard_impact(f);
    fighter_resolve_hit(f);
}

#define GI(o) (*(int *)((char *)gs + (o)))
#define GF(o) (*(Fighter **)((char *)gs + (o)))
#define D54(p) (*(float *)((char *)(p) + 0x7D54))
#define ID character.i_5C30
typedef struct { int v[3]; } Int3;

/**/
/* Judges the end of a round and writes the result */
void round_judge(void) {
    Fighter *f, *g;
    struct {
        int a, b;
    } down, over;
    int side[2];
    int *d, *o;
    int i, both, again;

    if (g_match.round_result)
        return;
    if (g_system_demo_kind)
        return;
    if (g_system_active_fighters < 2)
        return;
    if (g_match.rule != 8 || !mission_judge(0)) {
        int a = g_fighters[0].defeat_kind, b = g_fighters[1].defeat_kind;
        if (a == 1 && b == 1) {
            g_match.round_result = 7;
        } else {
            if (a == 1 || b == 1) {
                g_match.round_result = 1;
                if (!(g_fighters[0].life < 239.5f && g_fighters[1].life < 239.5f))
                    g_match.round_result = 2;
            } else if (a == 3 && b == 3) {
                g_match.round_result = 8;
            } else if (a == 3 || b == 3) {
                while (0); /* SHC regalloc barrier */
                g_match.round_result = 3;
                goto in;
            } else {
                while (0); /* SHC regalloc barrier */
                if (g_match.time_up) {
                    if ((int)(g_fighters[0].life + 0.5f) == (int)(g_fighters[1].life + 0.5f)) {
                        g_match.round_result = 9;
                        g_fighters[0].defeat_kind = g_fighters[1].defeat_kind = 4;
                    } else {
                        g_match.round_result = 4;
                        if (g_fighters[0].life < g_fighters[1].life)
                            g_fighters[0].defeat_kind = 4;
                        else
                            g_fighters[1].defeat_kind = 4;
                    }
                } else if (a == 6 || b == 6) {
                    g_match.round_result = 6;
                    goto in;
                } else {
                    while (0); /* SHC regalloc barrier */
                    if (g_match.round_result == 0)
                        return;
                }
            }
in: ;
        }
    }
    if (g_match.rule == 8)
        mission_judge(1);
    round_set_scene(22);
    if (0) d = o; /* SHC regalloc barrier */
    down.b = 0;
    down.a = 0;
    *(o = &over.a) = over.b = 0;
    side[0] = g_fighters[0].round_wins;
    side[1] = g_fighters[1].round_wins;
    for (i = 0; i < 2; i++) {
        g = &g_fighters[i];
        f = g->opponent;
        if (f->defeat_kind) {
            fighter_add_round_wins(g, 1);
            ((Cell *)&down)[(int)(i + 1u) - 1].v = 1;
            f->input_enabled = 0;
            f->rounds_survived = 0;
            switch (g_match.rule) {
            case 7:
                g_battle_mode_work.team.foe[f->side][side[(int)(i + 1u) - 1]] = side[f->side];
                if (g->defeat_kind) {
                    g_battle_mode_work.team.mark[i][side[f->side]] = g_battle_mode_work.team.mark[f->side][side[(int)(i + 1u) - 1]] = 2;
                } else {
                    g_battle_mode_work.team.mark[i][side[f->side]] = 1;
                    g_battle_mode_work.team.mark[f->side][side[i]] = 3;
                }
                if (f->defeat_kind == 3)
                    g_battle_mode_work.team.count[f->side]++;
            case 4:
            case 5:
                f->rounds_since_entry = 0;
                break;
            }
        }
        if (g_match.rule != 7) {
            if (g->round_wins >= g->rounds_to_win)
                o[i] = 1;
        } else {
            if (g->round_wins >= f->rounds_to_win)
                o[i] = 1;
        }
    }
    d = &down.a;
    if (*d || down.b) {
        if (*d && down.b) {
            g_match.winner_side = g_match.loser_side = -1;
            if (over.a && !over.b) {
                g_match.winner_side = 0;
                g_match.loser_side = 1;
            }
            if (!over.a && over.b) {
                g_match.winner_side = 1;
                g_match.loser_side = 0;
            }
        } else if (*d) {
            g_match.winner_side = 0;
            g_match.loser_side = 1;
        } else {
            g_match.winner_side = 1;
            g_match.loser_side = 0;
        }
    }
    if (g_match.winner_side != -1)
        g_fighters[g_match.winner_side].defeat_kind = 0;
    o = &over.a;
    if (0) *o = 0; /* SHC regalloc barrier */
    if (0) g_fighters[1].defeat_kind = again;
    if (!*o && !over.b)
        return;
    f = &g_fighters[g_match.winner_side];
    if (0) f = g; /* SHC regalloc barrier */
    g = f->opponent;
    again = 0;
    if (*o && over.b) both = 1;
    else both = 0;
    switch (g_match.rule) {
    case 1:
    case 2:
        if (both && g_match_sudden_death == 0)
            again = 1;
        break;
    }
    if (again) {
        g_match.sudden_death = 1;
        g_match.winner_side = g_match.loser_side = -1;
        return;
    }
    while (0); /* SHC regalloc barrier */
    if (g_match.is_versus || g_match.rule == 7) {
        g_match.battle_outcome = 1;
        if (both) {
            switch (g_match.rule) {
            case 3:
                g_battle_mode_work.vs.draws++;
                g_battle_mode_work.vs.draws = g_battle_mode_work.vs.draws > 99 ? 99 : g_battle_mode_work.vs.draws;
                save_add_character_draw(g_fighters[0].ID);
                save_add_character_draw(g_fighters[1].ID);
                break;
            case 7:
                break;
            case 8:
                g_match.winner_side = g_match.player_side;
                g_match.loser_side = g_match.cpu_side;
                f = &g_fighters[g_match.winner_side];
                f->defeat_kind = 0;
                g = f->opponent;
                fighter_add_round_wins(g, -1);
                break;
            default:
                g_match.winner_side = 1 - g_match.streak_side;
                g_match.loser_side = g_match.streak_side;
                f = &g_fighters[g_match.winner_side];
                f->defeat_kind = 0;
                f->rounds_since_entry = 1;
                g = f->opponent;
                fighter_add_round_wins(g, -1);
                fighter_clear_win_streak(&g_fighters[g_match.loser_side]);
                break;
            }
        }
        if (g_match.winner_side < 0)
            return;
        if (g_match.rule != 7) {
            if (g_match.rule != 12) {
                save_add_character_win(f->ID);
                save_add_character_loss(g->ID);
            }
            fighter_push_win_streak(f);
            fighter_clear_win_streak(g);
        }
        if (g_match.rule == 3) {
            g_battle_mode_work.vs.wins[g_match.winner_side]++;
            i = g_battle_mode_work.vs.wins[g_match.winner_side];
            g_battle_mode_work.vs.wins[g_match.winner_side] = i > 99 ? 99 : i;
        }
        if (!g_match.continue_disabled) {
            switch (g_match.rule) {
            case 7:
                return;
            case 3:
                return;
            }
            while (0); /* SHC regalloc barrier */
            g_match.continue_side = g->side;
            continue_start(g);
        } else
            g_fighters[0].join_locked = g_fighters[1].join_locked = 1;
        return;
    }
    if (both) {
        if (0) again = both; /* SHC regalloc barrier */
        if (g_match.player_fighter->damage_scale == 0.0f) {
            g_match.winner_side = g_match.cpu_side;
            g_match.loser_side = g_match.player_side;
            f = &g_fighters[g_match.winner_side];
            f->defeat_kind = 0;
            f->rounds_since_entry = 1;
            g = f->opponent;
            fighter_add_round_wins(g, -1);
            while (0); /* SHC regalloc barrier */
            goto lose;
        }
        g_match.winner_side = g_match.player_side;
        if (0) g_fighters[0].defeat_kind = 0; /* SHC regalloc barrier */
        g_match.loser_side = g_match.cpu_side;
        g_match.battle_outcome = 2;
        while (0); /* SHC regalloc barrier */
        f = &g_fighters[g_match.winner_side];
        if (0) g_match_sudden_death = again; /* SHC regalloc barrier */
        f->defeat_kind = 0;
        f->rounds_since_entry = 1;
        g = f->opponent;
        fighter_add_round_wins(g, -1);
        if (!(f->life > 0.0f))
            f->life = 0.0000001f;
        hud_life_chips_reset_all();
    }
    if (g_fighters[0].control_type == 0 && over.a || g_fighters[1].control_type == 0 && over.b) {
        g_match.battle_outcome = 2;
        if (g_match.stage_number >= 6)
            g_match.cpu_fighter->join_locked = -1;
    } else {
lose:
        g_match.battle_outcome = 3;
        g_match.continue_side = g_match.loser_side;
        if (mode_locks_loser_side(g_match.rule))
            g_fighters[g_match.cpu_side].join_locked = 1;
    }
    f = g_match.player_fighter;
    g = f->opponent;
    switch (g_match.rule) {
    case 4:
    case 5:
        g_battle_mode_work.run.id = f->ID;
        g_battle_mode_work.run.sub = f->costume;
        if (g_match.battle_outcome == 2) {
            g_battle_mode_work.run.beat[g->ID]++;
            fighter_push_win_streak(g_match.player_fighter);
        }
        break;
    case 2:
        if (g_match.battle_outcome != 2)
            break;
        i = g_match.stage_number;
        g_battle_mode_work.log.id = f->ID;
        g_battle_mode_work.log.sub = f->costume;
        g_battle_mode_work.log.foe[i] = g->ID;
        g_battle_mode_work.log.foe_sub[i] = g->costume;
        g_battle_mode_work.log.count = i + 1;
        g_battle_mode_work.log.rounds[i] = f->unk_7CC0;
        g_battle_mode_work.log.foe_rounds[i] = g->unk_7CC0;
        *(Int3 *)g_battle_mode_work.log.fight_time[i] = *(Int3 *)&g_match.stage_time;
        *(Int3 *)g_battle_mode_work.log.total_time = *(Int3 *)&g_match.total_time;
        game_time_remove_whole_part(&g_match.stage_time);
    case 1:
        if (g_match.battle_outcome == 2 && g_match.stage_number + 1 == 8) {
            g_match.battle_outcome = 4;
            g_match.cpu_fighter->join_locked = -1;
            g_system_pause_allowed = 0;
        }
        break;
    }
}