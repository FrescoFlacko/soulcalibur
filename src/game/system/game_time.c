/* @unit 8c01c240-8c01c3a0 -round=zero -speed */
/* Round and lap times: ticks (4096 to a hundredth of a second) split into minutes, seconds and
   hundredths. */
#include "game/fighter.h"

extern GameTime g_match_clock;
extern int g_system_mode_time;

void game_time_remove_whole_part(GameTime *game_time)
{
    game_time->ticks -= ((game_time->min * 60 + game_time->sec) * 100 + game_time->frac) << 12;
}

void game_time_advance(GameTime *game_time, int frames)
{
    register int v;
    if (!game_time->overflow)
        game_time->ticks += frames * 6826;
    if (game_time->ticks < 0) {
        game_time->ticks = 0;
        game_time->overflow = 1;
    }
    v = game_time->ticks;
    if (game_time != (&g_match_clock)) {
        game_time->min = v / 0x1770000;
        v -= game_time->min * 0x1770000;
        game_time->sec = v / 0x64000;
        v -= game_time->sec * 0x64000;
        game_time->frac = v / 4096;
    } else {
        game_time->min = 0;
        game_time->sec = v / 0x64000;
        v -= game_time->sec * 0x64000;
        game_time->frac = v / 4096;
    }
    if (game_time->min > 59) {
        game_time->min = 59;
        game_time->sec = 59;
        game_time->frac = 99;
        game_time->overflow = 1;
    }
}

float mode_time_get_ramp(int start, int span)
{
    float x = (g_system_mode_time - start) + span;
    float y;
    if (x < 0.0f)
        return 0.0f;
    return ((x / ((float)span)) < 1.0f) ? (x / ((float)span)) : (1.0f);
}
