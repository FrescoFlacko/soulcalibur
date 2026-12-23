/* @unit 8c02d1a0-8c02d2e0 @fill NOP:00 -round=zero -speed */
#include "game/fighter.h"

extern GameState g_match;
extern int g_mission_condition_id;
extern int mission_condition_affects(Fighter *f, int a, int b);

int mission_targets_one_side(Fighter *f)
{
    GameState *gs = &g_match;

    if (gs->rule != 8 || gs->mission_target_side == -1)
        return 0;
    return mission_condition_affects(f, gs->mission_target_kind, gs->mission_target_side);
}

int mission_fighter_has_condition(Fighter *f, int kind)
{
    GameState *gs = &g_match;

    if (gs->rule == 8 && mission_condition_affects(f, gs->mission_target_kind, gs->mission_target_side) && gs->mission_condition == kind)
        return 1;
    return 0;
}

int mission_has_guardable_immunity(Fighter *f)
{
    return mission_fighter_has_condition(f, 11);
}

int mission_has_shifting_wind(Fighter *f)
{
    return mission_fighter_has_condition(f, 31);
}

int mission_has_charge_bonus(Fighter *f)
{
    return mission_fighter_has_condition(f, 33) | mission_fighter_has_condition(f, 34);
}

int mission_is_enemy_wave_rule(void)
{
    GameState *gs = &g_match;

    if (gs->rule != 8)
        return 0;
    return gs->mission_condition == 15;
}

int mission_is_hit_limit_rule(void)
{
    return g_mission_condition_id == 10;
}
