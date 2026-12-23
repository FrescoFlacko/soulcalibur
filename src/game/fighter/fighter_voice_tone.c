/* @unit 8c012960-8c012aa0 -round=zero -speed */
#include "game/fighter.h"

extern GameState g_match;

#define MAXI(a, b) ((a) > (b) ? (a) : (b))
float fighter_calc_voice_tone_base(Fighter *obj)
{
    float r, t;
    int n;

    r = (float)g_match.round_number * 0.125f / (float)(g_match.rounds_to_win * 2);
    if (g_match.is_versus) {
        t = (float)((obj->opponent->win_streak - obj->win_streak) < 0 ? 0 : (obj->opponent->win_streak - obj->win_streak)) < 16 ? (float)((obj->opponent->win_streak - obj->win_streak) < 0 ? 0 : (obj->opponent->win_streak - obj->win_streak)) : 16; r += t * 0.375f / 16.0f;
    } else {
        t = (float)g_match.stage_number + -0.375f; if (t < 0.0f) t = 0.0f; t = t * 0.375f / 7.625f; r += t;
    }
    return r;
}

float fighter_calc_voice_tone_tension(Fighter *obj) {
    float t;
    float u;
    t = obj->opponent->life - obj->life;
    if (t < 0.0f)
        t = 0.0f;
    t = (t * 0.25f) / 240.0f;
    u = ((20 - g_match.clock_seconds) < 0) ? (0) : (20 - g_match.clock_seconds);
    u = (u * 0.25f) / 20.0f;
    t += u;
    return t;
}

void fighter_clear_hit_shakes(Fighter *obj)
{
    obj->first_hit_shake = obj->second_hit_shake = 0;
}
