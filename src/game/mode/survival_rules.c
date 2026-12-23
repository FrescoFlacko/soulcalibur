/* @unit 8c029c60-8c029e40 -round=zero -speed */
#include "game/battle.h"

extern GameState g_match;
extern int g_consecutive_win_count;
extern int g_match_result;
extern char k_fmt_life_bonus_log[];
extern void mission_grant_round_recovery(Fighter *f);
extern void debug_log_stub(char *fmt, ...);

int survival_get_boss(void)
{
    int n = g_consecutive_win_count;

    if (n % 10 == 9) {
        if (((n / 10) & 1) == 0)
            return 20;
        return 19;
    }
    return 0;
}

int survival_next_is_regular(void)
{
    if (g_match_result == 2 && !survival_get_boss())
        return 1;
    return 0;
}

void fighter_grant_life_bonus(Fighter *f)
{
    float scale = 40.0f;
    GameState *gs = &g_match;
    float x, y, z, bonus, mul, t;
    int n, m;

    switch (gs->rule) {
    case 4:
        if (gs->battle_outcome != 2)
            return;
        if (f == gs->cpu_fighter)
            return;
        n = gs->stage_number;
        x = -((m = n, ++m, n) * 1.0f / 500.0f) + 1.0f;
        x = x < 0.0f ? 0.0f : x;
        if (m % 10 == 0)
            scale = 60.0f;
        break;
    case 7:
        x = 1.0f;
        break;
    case 8:
        mission_grant_round_recovery(f);
        return;
    default:
        return;
    }
    mul = 1.0f;
    if (gs->round_result != 3) {
        y = (1800 - gs->round_time) / 1800.0f;
        t = y * 40.0f;
        y = t < 0.0f ? 0.0f : t;
    } else {
        y = 0.0f;
    }
    t = -(f->life / 240.0f) + 1.0f;
    z = sqrt(t) * 50.0f;
    bonus = 0.0f;
    f->life_recovery = (scale + (y + z + bonus) * mul) * x;
    f->life_bonus = f->life_recovery;
    f->life_bonus_time = y;
    f->life_bonus_damage = z;
    f->life_bonus_scale = x;
    debug_log_stub(k_fmt_life_bonus_log, f->player_number, x, f->life_recovery, y, z, scale);
}
