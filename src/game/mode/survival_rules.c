/* @unit 8c029c60-8c029e40 -round=zero -speed */
/* Survival mode: when a boss comes, and the life won back after a fight. */
#include "game/battle.h"
#include "game/sc_gameplay_defs.h"

extern GameState g_match;
extern int g_consecutive_win_count;
extern int g_match_result;
extern char k_fmt_life_bonus_log[];
extern void mission_grant_round_recovery(Fighter *f);
extern void debug_log_stub(char *fmt, ...);

/* Every tenth opponent is a boss, by turns Cervantes and Inferno. */
#define WINS_PER_BOSS 10
#define LAST_WIN_BEFORE_BOSS 9

int survival_get_boss(void)
{
    int wins = g_consecutive_win_count;

    if (wins % WINS_PER_BOSS == LAST_WIN_BEFORE_BOSS) {
        if (((wins / WINS_PER_BOSS) & 1) == 0)
            return SC_CHAR_CERVANTES;
        return SC_CHAR_INFERNO;
    }
    return 0;
}

int survival_next_is_regular(void)
{
    if (g_match_result == SC_RESULT_PERFECT && !survival_get_boss())
        return 1;
    return 0;
}

/* Life that is given back after a win. */
#define BONUS 40.0f
#define BONUS_TIME 40.0f
#define BONUS_BOSS 60.0f
#define BONUS_LOW_LIFE 50.0f
#define STAGES_FOR_NO_BONUS 500.0f
#define FAST_WIN_FRAMES 1800
#define FAST_WIN_FRAMES_F 1800.0f

void fighter_grant_life_bonus(Fighter *f)
{
    float scale = BONUS;
    GameState *game = &g_match;
    float x, y, z, bonus, mul, missing;
    int stage, stage_after;

    switch (game->rule) {
    case SC_RULE_SURVIVAL:
        if (game->battle_outcome != SC_OUTCOME_PLAYER_WON)
            return;
        if (f == game->cpu_fighter)
            return;
        stage = game->stage_number;
        x = -((stage_after = stage, ++stage_after, stage) * 1.0f / STAGES_FOR_NO_BONUS) + 1.0f;
        x = x < 0.0f ? 0.0f : x;
        if (stage_after % WINS_PER_BOSS == 0)
            scale = BONUS_BOSS;
        break;
    case SC_RULE_TEAM_BATTLE:
        x = 1.0f;
        break;
    case SC_RULE_MISSION:
        mission_grant_round_recovery(f);
        return;
    default:
        return;
    }
    mul = 1.0f;
    if (game->round_result != SC_RESULT_RING_OUT) {
        y = (FAST_WIN_FRAMES - game->round_time) / FAST_WIN_FRAMES_F;
        missing = y * BONUS_TIME;
        y = missing < 0.0f ? 0.0f : missing;
    } else {
        y = 0.0f;
    }
    missing = -(f->life / SC_MAX_LIFE) + 1.0f;
    z = sqrt(missing) * BONUS_LOW_LIFE;
    bonus = 0.0f;
    f->life_recovery = (scale + (y + z + bonus) * mul) * x;
    f->life_bonus = f->life_recovery;
    f->life_bonus_time = y;
    f->life_bonus_damage = z;
    f->life_bonus_scale = x;
    debug_log_stub(k_fmt_life_bonus_log, f->player_number, x, f->life_recovery, y, z, scale);
}
