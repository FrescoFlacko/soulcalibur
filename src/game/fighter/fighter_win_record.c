/* @unit 8c013aa0-8c013ce0 -round=zero -speed */
#include "game/combat.h"

extern GameState g_match;
extern int mission_check_parry_immunity(Fighter *f);

void fighter_count_move_use(Fighter *f)
{
    int i = f->move_bank << 12 | f->move_number;

    if (f->move_bank)
        return;
    if (f->move_number >= 1000)
        return;
    if (f->use_count[i] < 255)
        f->use_count[i]++;
}

float fighter_calc_push_weight(Fighter *f)
{
    float x;
    float s;
    float t;
    float y;
    if ((g_match.rule == 8) && (mission_check_parry_immunity(f) == 1))
        return 0.0f;
    if (f->lying || f->ringout_state)
        x = 0.25f;
    else
        if (f->airborne) {
        if (!f->reaction)
            x = 1.5f;
        else
            x = 0.625f;
    }
    else
        if (f->is_running || (f->move_flags & 0x10000000))
        x = 1.5f;
    else
        if (f->crouching)
        x = 0.5625f;
    else
        x = 1.0f;
    if (f->attack_phase)
        x *= 0.1875f;
    s = f->approach_delta;
    y = f->center_distance - f->opponent->center_distance;
    if (s < 0.0f)
        t = ((-s) > 0.1875f) ? (0.1875f) : (-s);
    else
        t = 0.0f;
    y = (y < 0.0f) ? (0.0f) : (y);
    y = (y > 2.048f) ? (2.048f) : (y);
    y /= 16.0f;
    t = ((t + y) > 0.25f) ? (0.25f) : (t + y);
    x -= (x * t) * 0.25f;
    if (x < 0.001f)
        x = 0.001f;
    return x;
}

void fighter_clear_win_streak(Fighter *f)
{
    signed char *p = f->trail;
    int i;

    for (i = 0; i < 64; i++)
        *p++ = 0;
    f->win_streak = 0;
}

void fighter_push_win_streak(Fighter *f)
{
    signed char *dst = &f->trail[63];
    signed char *src = dst - 1;
    GameState *gs;
    int i;

    for (i = 0; i < 63; i++)
        *dst-- = *src--;
    *dst = f->opponent->character.b_5C30;
    f->win_streak++;
    gs = &g_match;
    gs->streak_side = f->side;
}

void fighter_add_round_wins(Fighter *f, int n)
{
    f->round_wins += n;
    f->unk_7CC0 += n;
}
