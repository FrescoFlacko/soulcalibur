/* @unit 8c0227c0-8c0233c0 @fill NOP:00 -round=zero -speed */
/* Decides who has won a round and why, and counts the rounds. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"
extern GameState g_match;
extern int g_system_active_fighters;
extern Fighter g_fighters[2];
extern int g_system_demo_kind, g_system_pause_allowed, g_match_sudden_death;
typedef union {
    struct {
        int wins[2];
        int draws;
    } vs;
    struct {
        int id, sub;
        int foe[8];
        int foe_sub[8];
        int count;
        int rounds[8];
        int foe_rounds[8];
        int fight_time[8][3];
        int total_time[3];
    } log;
    struct {
        int id, sub;
        int beat[8];
    } run;
    struct {
        char pad[0xD0];
        int foe[2][8];
        int mark[2][8];
        char pad_150[8];
        int count[2];
    } team;
} Record;
typedef struct {
    int v;
} Cell;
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

/* How the blend after a contact grows, slows down and goes back. */
#define CONTACT_MAX_STEP 0.03125f
#define CONTACT_FREE_FRAMES 16
#define CONTACT_MOVE_LIMIT 0.01f
#define CONTACT_STEP_DECAY 0.75f
#define CONTACT_STEP_BACK 0.0001220703125f
#define CONTACT_LEAST_STEP (-0.0625f)
#define UNHURT_LIFE 239.5f /* both above this at time up is not a win for either */
#define TEAM_MARK_OUT 3
#define MAX_SHOWN_WINS 99
#define ALMOST_NO_LIFE 0.0000001f
#define LAST_REGULAR_STAGE 6
#define ARCADE_STAGES 8

void fighter_check_incoming_hit(Fighter *f)
{
    GameState *gs;
    if (f->active == 0)
        return;
    gs = &g_match;
    if (gs->paused || gs->scene == SC_SCENE_REPLAY)
        return;
    if (f->contact_blend_on && g_system_active_fighters >= 2) {
        float step = f->contact_blend_step;
        if (0)
            step = 1.0f; /* SHC regalloc barrier */
        if (f->unk_00A4) {
            float rest = -f->contact_blend + 1.0f;
            float push;
            float max_step = CONTACT_MAX_STEP;
            int frames = CONTACT_FREE_FRAMES - f->contact_free_time;
            push = (rest = rest * rest, rest) *
                   (float)((frames < 0 ? 0 : frames) / CONTACT_FREE_FRAMES) * max_step;
            step += push * rest;
            step = step > max_step ? max_step : step;
            f->contact_decay_time = f->contact_free_time = 0;
            f->contact_free_time = 0;
        } else {
            if (step > CONTACT_MOVE_LIMIT)
                step *= CONTACT_STEP_DECAY;
            else if (f->contact_decay_time++ > CONTACT_FREE_FRAMES) {
                step -= CONTACT_STEP_BACK;
                step = CONTACT_LEAST_STEP > step ? CONTACT_LEAST_STEP : step;
            }
            f->contact_free_time++;
        }
        f->contact_blend += step;
        f->contact_blend = 1.0f > f->contact_blend ? f->contact_blend : 1.0f;
        f->contact_blend = f->contact_blend > 0.0f ? f->contact_blend : 0.0f;
        f->contact_blend_step = step;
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
typedef struct {
    int v[3];
} Int3;

/**/
/* Judges the end of a round and writes the result */
void round_judge(void)
{
    Fighter *f, *opp;
    struct {
        int a, b;
    } down, over;
    int wins[2];
    int *down_of, *over_of;
    int i, both_over, play_again;

    if (g_match.round_result)
        return;
    if (g_system_demo_kind)
        return;
    if (g_system_active_fighters < 2)
        return;
    if (g_match.rule != SC_RULE_MISSION || !mission_judge(0)) {
        int defeat_1 = g_fighters[0].defeat_kind, defeat_2 = g_fighters[1].defeat_kind;
        if (defeat_1 == SC_DEFEAT_KO && defeat_2 == SC_DEFEAT_KO) {
            g_match.round_result = SC_RESULT_DOUBLE_KO;
        } else {
            if (defeat_1 == SC_DEFEAT_KO || defeat_2 == SC_DEFEAT_KO) {
                g_match.round_result = SC_RESULT_KO;
                if (!(g_fighters[0].life < UNHURT_LIFE && g_fighters[1].life < UNHURT_LIFE))
                    g_match.round_result = SC_RESULT_PERFECT;
            } else if (defeat_1 == SC_DEFEAT_RING_OUT && defeat_2 == SC_DEFEAT_RING_OUT) {
                g_match.round_result = SC_RESULT_DOUBLE_RING_OUT;
            } else if (defeat_1 == SC_DEFEAT_RING_OUT || defeat_2 == SC_DEFEAT_RING_OUT) {
                while (0)
                    ; /* SHC regalloc barrier */
                g_match.round_result = SC_RESULT_RING_OUT;
                goto in;
            } else {
                while (0)
                    ; /* SHC regalloc barrier */
                if (g_match.time_up) {
                    if ((int)(g_fighters[0].life + 0.5f) == (int)(g_fighters[1].life + 0.5f)) {
                        g_match.round_result = SC_RESULT_DRAW;
                        g_fighters[0].defeat_kind = g_fighters[1].defeat_kind = SC_DEFEAT_TIME_UP;
                    } else {
                        g_match.round_result = SC_RESULT_TIME_UP;
                        if (g_fighters[0].life < g_fighters[1].life)
                            g_fighters[0].defeat_kind = SC_DEFEAT_TIME_UP;
                        else
                            g_fighters[1].defeat_kind = SC_DEFEAT_TIME_UP;
                    }
                } else if (defeat_1 == SC_DEFEAT_GIVE_UP || defeat_2 == SC_DEFEAT_GIVE_UP) {
                    g_match.round_result = SC_RESULT_GIVE_UP;
                    goto in;
                } else {
                    while (0)
                        ; /* SHC regalloc barrier */
                    if (g_match.round_result == SC_RESULT_NONE)
                        return;
                }
            }
        in:;
        }
    }
    if (g_match.rule == SC_RULE_MISSION)
        mission_judge(1);
    round_set_scene(SC_SCENE_KO);
    if (0)
        down_of = over_of; /* SHC regalloc barrier */
    down.b = 0;
    down.a = 0;
    *(over_of = &over.a) = over.b = 0;
    wins[0] = g_fighters[0].round_wins;
    wins[1] = g_fighters[1].round_wins;
    /* Give the win to the opponent of every fighter who lost, and see who has won the match. */
    for (i = 0; i < 2; i++) {
        opp = &g_fighters[i];
        f = opp->opponent;
        if (f->defeat_kind) {
            fighter_add_round_wins(opp, 1);
            ((Cell *)&down)[(int)(i + 1u) - 1].v = 1;
            f->input_enabled = 0;
            f->rounds_survived = 0;
            switch (g_match.rule) {
            case SC_RULE_TEAM_BATTLE:
                g_battle_mode_work.team.foe[f->side][wins[(int)(i + 1u) - 1]] = wins[f->side];
                if (opp->defeat_kind) {
                    g_battle_mode_work.team.mark[i][wins[f->side]] =
                        g_battle_mode_work.team.mark[f->side][wins[(int)(i + 1u) - 1]] = 2;
                } else {
                    g_battle_mode_work.team.mark[i][wins[f->side]] = 1;
                    g_battle_mode_work.team.mark[f->side][wins[i]] = TEAM_MARK_OUT;
                }
                if (f->defeat_kind == SC_DEFEAT_RING_OUT)
                    g_battle_mode_work.team.count[f->side]++;
            case SC_RULE_SURVIVAL:
            case SC_RULE_EXTRA_SURVIVAL:
                f->rounds_since_entry = 0;
                break;
            }
        }
        if (g_match.rule != SC_RULE_TEAM_BATTLE) {
            if (opp->round_wins >= opp->rounds_to_win)
                over_of[i] = 1;
        } else {
            if (opp->round_wins >= f->rounds_to_win)
                over_of[i] = 1;
        }
    }
    /* The winner of the round. */
    down_of = &down.a;
    if (*down_of || down.b) {
        if (*down_of && down.b) {
            g_match.winner_side = g_match.loser_side = -1;
            if (over.a && !over.b) {
                g_match.winner_side = 0;
                g_match.loser_side = 1;
            }
            if (!over.a && over.b) {
                g_match.winner_side = 1;
                g_match.loser_side = 0;
            }
        } else if (*down_of) {
            g_match.winner_side = 0;
            g_match.loser_side = 1;
        } else {
            g_match.winner_side = 1;
            g_match.loser_side = 0;
        }
    }
    if (g_match.winner_side != -1)
        g_fighters[g_match.winner_side].defeat_kind = SC_DEFEAT_NONE;
    over_of = &over.a;
    if (0)
        *over_of = 0; /* SHC regalloc barrier */
    if (0)
        g_fighters[1].defeat_kind = play_again; /* SHC regalloc barrier */
    /* The match goes on until a side has enough wins. */
    if (!*over_of && !over.b)
        return;
    f = &g_fighters[g_match.winner_side];
    if (0)
        f = opp; /* SHC regalloc barrier */
    opp = f->opponent;
    play_again = 0;
    if (*over_of && over.b)
        both_over = 1;
    else
        both_over = 0;
    switch (g_match.rule) {
    case SC_RULE_ARCADE:
    case SC_RULE_TIME_ATTACK:
        if (both_over && g_match_sudden_death == 0)
            play_again = 1;
        break;
    }
    if (play_again) {
        g_match.sudden_death = 1;
        g_match.winner_side = g_match.loser_side = -1;
        return;
    }
    while (0)
        ; /* SHC regalloc barrier */
    /* A match between two players or teams. */
    if (g_match.is_versus || g_match.rule == SC_RULE_TEAM_BATTLE) {
        g_match.battle_outcome = SC_OUTCOME_VERSUS_DECIDED;
        if (both_over) {
            switch (g_match.rule) {
            case SC_RULE_VERSUS:
                g_battle_mode_work.vs.draws++;
                g_battle_mode_work.vs.draws = g_battle_mode_work.vs.draws > MAX_SHOWN_WINS
                                                  ? MAX_SHOWN_WINS
                                                  : g_battle_mode_work.vs.draws;
                save_add_character_draw(g_fighters[0].ID);
                save_add_character_draw(g_fighters[1].ID);
                break;
            case SC_RULE_TEAM_BATTLE:
                break;
            case SC_RULE_MISSION:
                g_match.winner_side = g_match.player_side;
                g_match.loser_side = g_match.cpu_side;
                f = &g_fighters[g_match.winner_side];
                f->defeat_kind = SC_DEFEAT_NONE;
                opp = f->opponent;
                fighter_add_round_wins(opp, -1);
                break;
            default:
                g_match.winner_side = 1 - g_match.streak_side;
                g_match.loser_side = g_match.streak_side;
                f = &g_fighters[g_match.winner_side];
                f->defeat_kind = SC_DEFEAT_NONE;
                f->rounds_since_entry = 1;
                opp = f->opponent;
                fighter_add_round_wins(opp, -1);
                fighter_clear_win_streak(&g_fighters[g_match.loser_side]);
                break;
            }
        }
        if (g_match.winner_side < 0)
            return;
        if (g_match.rule != SC_RULE_TEAM_BATTLE) {
            if (g_match.rule != SC_RULE_BATTLE_THEATER) {
                save_add_character_win(f->ID);
                save_add_character_loss(opp->ID);
            }
            fighter_push_win_streak(f);
            fighter_clear_win_streak(opp);
        }
        if (g_match.rule == SC_RULE_VERSUS) {
            g_battle_mode_work.vs.wins[g_match.winner_side]++;
            i = g_battle_mode_work.vs.wins[g_match.winner_side];
            g_battle_mode_work.vs.wins[g_match.winner_side] =
                i > MAX_SHOWN_WINS ? MAX_SHOWN_WINS : i;
        }
        if (!g_match.continue_disabled) {
            switch (g_match.rule) {
            case SC_RULE_TEAM_BATTLE:
                return;
            case SC_RULE_VERSUS:
                return;
            }
            while (0)
                ; /* SHC regalloc barrier */
            g_match.continue_side = opp->side;
            continue_start(opp);
        } else
            g_fighters[0].join_locked = g_fighters[1].join_locked = 1;
        return;
    }
    /* Both sides reached their last win at once: against the CPU the player wins. */
    if (both_over) {
        if (0)
            play_again = both_over; /* SHC regalloc barrier */
        if (g_match.player_fighter->damage_scale == 0.0f) {
            g_match.winner_side = g_match.cpu_side;
            g_match.loser_side = g_match.player_side;
            f = &g_fighters[g_match.winner_side];
            f->defeat_kind = SC_DEFEAT_NONE;
            f->rounds_since_entry = 1;
            opp = f->opponent;
            fighter_add_round_wins(opp, -1);
            while (0)
                ; /* SHC regalloc barrier */
            goto lose;
        }
        g_match.winner_side = g_match.player_side;
        if (0)
            g_fighters[0].defeat_kind = 0; /* SHC regalloc barrier */
        g_match.loser_side = g_match.cpu_side;
        g_match.battle_outcome = SC_OUTCOME_PLAYER_WON;
        while (0)
            ; /* SHC regalloc barrier */
        f = &g_fighters[g_match.winner_side];
        if (0)
            g_match_sudden_death = play_again; /* SHC regalloc barrier */
        f->defeat_kind = SC_DEFEAT_NONE;
        f->rounds_since_entry = 1;
        opp = f->opponent;
        fighter_add_round_wins(opp, -1);
        if (!(f->life > 0.0f))
            f->life = ALMOST_NO_LIFE;
        hud_life_chips_reset_all();
    }
    if (g_fighters[0].control_type == SC_CONTROL_HUMAN && over.a ||
        g_fighters[1].control_type == SC_CONTROL_HUMAN && over.b) {
        g_match.battle_outcome = SC_OUTCOME_PLAYER_WON;
        if (g_match.stage_number >= LAST_REGULAR_STAGE)
            g_match.cpu_fighter->join_locked = -1;
    } else {
    lose:
        g_match.battle_outcome = SC_OUTCOME_PLAYER_LOST;
        g_match.continue_side = g_match.loser_side;
        if (mode_locks_loser_side(g_match.rule))
            g_fighters[g_match.cpu_side].join_locked = 1;
    }
    /* Results that the mode keeps. */
    f = g_match.player_fighter;
    opp = f->opponent;
    switch (g_match.rule) {
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
        g_battle_mode_work.run.id = f->ID;
        g_battle_mode_work.run.sub = f->costume;
        if (g_match.battle_outcome == SC_OUTCOME_PLAYER_WON) {
            g_battle_mode_work.run.beat[opp->ID]++;
            fighter_push_win_streak(g_match.player_fighter);
        }
        break;
    case SC_RULE_TIME_ATTACK:
        if (g_match.battle_outcome != SC_OUTCOME_PLAYER_WON)
            break;
        i = g_match.stage_number;
        g_battle_mode_work.log.id = f->ID;
        g_battle_mode_work.log.sub = f->costume;
        g_battle_mode_work.log.foe[i] = opp->ID;
        g_battle_mode_work.log.foe_sub[i] = opp->costume;
        g_battle_mode_work.log.count = i + 1;
        g_battle_mode_work.log.rounds[i] = f->unk_7CC0;
        g_battle_mode_work.log.foe_rounds[i] = opp->unk_7CC0;
        *(Int3 *)g_battle_mode_work.log.fight_time[i] = *(Int3 *)&g_match.stage_time;
        *(Int3 *)g_battle_mode_work.log.total_time = *(Int3 *)&g_match.total_time;
        game_time_remove_whole_part(&g_match.stage_time);
    case SC_RULE_ARCADE:
        if (g_match.battle_outcome == SC_OUTCOME_PLAYER_WON &&
            g_match.stage_number + 1 == ARCADE_STAGES) {
            g_match.battle_outcome = SC_OUTCOME_MODE_CLEARED;
            g_match.cpu_fighter->join_locked = -1;
            g_system_pause_allowed = 0;
        }
        break;
    }
}