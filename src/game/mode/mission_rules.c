/* @unit 8c02d1a0-8c02d2e0 @fill NOP:00 -round=zero -speed */
/* Short questions about the running mission's conditions. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

extern GameState g_match;
extern int g_mission_condition_id;
extern int mission_condition_affects(Fighter *f, int a, int b);

int mission_targets_one_side(Fighter *f)
{
    GameState *game = &g_match;

    if (game->rule != SC_RULE_MISSION || game->mission_target_side == -1)
        return 0;
    return mission_condition_affects(f, game->mission_target_kind, game->mission_target_side);
}

int mission_fighter_has_condition(Fighter *f, int kind)
{
    GameState *game = &g_match;

    if (game->rule == SC_RULE_MISSION &&
        mission_condition_affects(f, game->mission_target_kind, game->mission_target_side) &&
        game->mission_condition == kind)
        return 1;
    return 0;
}

/* Numbers of the conditions, as in the tables of mission.c. */
#define CONDITION_GUARDABLE_IMMUNITY 11
#define CONDITION_SHIFTING_WIND 31
#define CONDITION_CHARGE_BONUS_1 33
#define CONDITION_CHARGE_BONUS_2 34

int mission_has_guardable_immunity(Fighter *f)
{
    return mission_fighter_has_condition(f, CONDITION_GUARDABLE_IMMUNITY);
}

int mission_has_shifting_wind(Fighter *f)
{
    return mission_fighter_has_condition(f, CONDITION_SHIFTING_WIND);
}

int mission_has_charge_bonus(Fighter *f)
{
    return mission_fighter_has_condition(f, CONDITION_CHARGE_BONUS_1) |
           mission_fighter_has_condition(f, CONDITION_CHARGE_BONUS_2);
}

int mission_is_enemy_wave_rule(void)
{
    GameState *game = &g_match;

    if (game->rule != SC_RULE_MISSION)
        return 0;
    return game->mission_condition == SC_MISSION_ENEMY_WAVE;
}

int mission_is_hit_limit_rule(void)
{
    return g_mission_condition_id == SC_MISSION_HIT_LIMIT;
}
