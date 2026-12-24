/* @unit 8c013aa0-8c013ce0 -round=zero -speed */
/* Counts moves used, win streaks and round wins; works out how hard a fighter is to push. */
#include "game/combat.h"
#include "game/sc_gameplay_defs.h"

extern GameState g_match;
extern int mission_check_parry_immunity(Fighter *f);

#define COUNTED_MOVES 1000
#define MOST_USES 255

void fighter_count_move_use(Fighter *f)
{
    int i = f->move_bank << SC_MOVE_BANK_SHIFT | f->move_number;

    if (f->move_bank)
        return;
    if (f->move_number >= COUNTED_MOVES)
        return;
    if (f->use_count[i] < MOST_USES)
        f->use_count[i]++;
}

/* What a fighter weighs when the two push each other. */
#define WEIGHT_LYING 0.25f
#define WEIGHT_AIRBORNE 1.5f
#define WEIGHT_LAUNCHED 0.625f
#define WEIGHT_CROUCHING 0.5625f

/* How far the weight gives way. */
#define ATTACK_WEIGHT_SCALE 0.1875f
#define WEIGHT_RUNNING 1.5f
#define MOVE_FLAG_28 0x10000000
#define APPROACH_MOST 0.1875f
#define HEIGHT_MOST 2.048f
#define HEIGHT_SCALE 16.0f
#define YIELD_MOST 0.25f
#define YIELD_SCALE 0.25f
#define WEIGHT_LEAST 0.001f
#define STREAK_LENGTH 64
#define STREAK_LAST 63

float fighter_calc_push_weight(Fighter *f)
{
    float x;
    float approach;
    float yield;
    float y;
    if ((g_match.rule == SC_RULE_MISSION) && (mission_check_parry_immunity(f) == 1))
        return 0.0f;
    if (f->lying || f->ringout_state)
        x = WEIGHT_LYING;
    else if (f->airborne) {
        if (!f->reaction)
            x = WEIGHT_AIRBORNE;
        else
            x = WEIGHT_LAUNCHED;
    } else if (f->is_running || (f->move_flags & MOVE_FLAG_28))
        x = WEIGHT_RUNNING;
    else if (f->crouching)
        x = WEIGHT_CROUCHING;
    else
        x = 1.0f;
    if (f->attack_phase)
        x *= ATTACK_WEIGHT_SCALE;
    approach = f->approach_delta;
    y = f->center_distance - f->opponent->center_distance;
    if (approach < 0.0f)
        yield = ((-approach) > APPROACH_MOST) ? (APPROACH_MOST) : (-approach);
    else
        yield = 0.0f;
    y = (y < 0.0f) ? (0.0f) : (y);
    y = (y > HEIGHT_MOST) ? (HEIGHT_MOST) : (y);
    y /= HEIGHT_SCALE;
    yield = ((yield + y) > YIELD_MOST) ? (YIELD_MOST) : (yield + y);
    x -= (x * yield) * YIELD_SCALE;
    if (x < WEIGHT_LEAST)
        x = WEIGHT_LEAST;
    return x;
}

void fighter_clear_win_streak(Fighter *f)
{
    signed char *p = f->trail;
    int i;

    for (i = 0; i < STREAK_LENGTH; i++)
        *p++ = 0;
    f->win_streak = 0;
}

void fighter_push_win_streak(Fighter *f)
{
    signed char *to = &f->trail[STREAK_LAST];
    signed char *from = to - 1;
    GameState *game;
    int i;

    for (i = 0; i < STREAK_LAST; i++)
        *to-- = *from--;
    *to = f->opponent->character.b_5C30;
    f->win_streak++;
    game = &g_match;
    game->streak_side = f->side;
}

void fighter_add_round_wins(Fighter *f, int rounds)
{
    f->round_wins += rounds;
    f->unk_7CC0 += rounds;
}
