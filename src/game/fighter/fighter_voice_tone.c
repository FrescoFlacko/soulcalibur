/* @unit 8c012960-8c012aa0 -round=zero -speed */
/* Voice pitch and tension of a fighter, and clearing of its hit shakes. */
#include "game/fighter.h"

extern GameState g_match;

#define MAXI(a, b) ((a) > (b) ? (a) : (b))

/* The voice gets higher as the match goes on. */
#define ROUND_TONE 0.125f
#define LONGEST_STREAK 16
#define STAGE_TONE 0.375f
#define STAGE_TONE_RANGE 7.625f
#define LIFE_TONE 0.25f
#define TIME_TONE 0.25f
#define HURRY_SECONDS 20
#define HURRY_SECONDS_F 20.0f

float fighter_calc_voice_tone_base(Fighter *obj)
{
    float tone, part;
    int streak;

    tone = (float)g_match.round_number * ROUND_TONE / (float)(g_match.rounds_to_win * 2);
    if (g_match.is_versus) {
        part = (float)((obj->opponent->win_streak - obj->win_streak) < 0
                           ? 0
                           : (obj->opponent->win_streak - obj->win_streak)) < LONGEST_STREAK
                   ? (float)((obj->opponent->win_streak - obj->win_streak) < 0
                                 ? 0
                                 : (obj->opponent->win_streak - obj->win_streak))
                   : LONGEST_STREAK;
        tone += part * 0.375f / 16.0f;
    } else {
        part = (float)g_match.stage_number + -STAGE_TONE;
        if (part < 0.0f)
            part = 0.0f;
        part = part * STAGE_TONE / STAGE_TONE_RANGE;
        tone += part;
    }
    return tone;
}

float fighter_calc_voice_tone_tension(Fighter *obj)
{
    float life_part;
    float time_part;
    life_part = obj->opponent->life - obj->life;
    if (life_part < 0.0f)
        life_part = 0.0f;
    life_part = (life_part * LIFE_TONE) / 240.0f;
    time_part = ((HURRY_SECONDS - g_match.clock_seconds) < 0)
                    ? (0)
                    : (HURRY_SECONDS - g_match.clock_seconds);
    time_part = (time_part * TIME_TONE) / HURRY_SECONDS_F;
    life_part += time_part;
    return life_part;
}

void fighter_clear_hit_shakes(Fighter *obj)
{
    obj->first_hit_shake = obj->second_hit_shake = 0;
}
