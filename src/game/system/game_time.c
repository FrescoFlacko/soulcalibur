/* @unit 8c01c240-8c01c3a0 -round=zero -speed */
#include "game/fighter.h"

extern GameTime g_match_clock;
extern int g_system_mode_time;

void game_time_remove_whole_part(GameTime *t)
{
    t->ticks -= ((t->min * 60 + t->sec) * 100 + t->frac) << 12;
}

void game_time_advance(GameTime *t, int n)
{
    register int v;
    if (!t->overflow)
        t->ticks += n * 6826;
    if (t->ticks < 0) {
        t->ticks = 0;
        t->overflow = 1;
    }
    v = t->ticks;
    if (t != (&g_match_clock)) {
        t->min = v / 0x1770000;
        v -= t->min * 0x1770000;
        t->sec = v / 0x64000;
        v -= t->sec * 0x64000;
        t->frac = v / 4096;
    }
    else
    {
        t->min = 0;
        t->sec = v / 0x64000;
        v -= t->sec * 0x64000;
        t->frac = v / 4096;
    }
    if (t->min > 59) {
        t->min = 59;
        t->sec = 59;
        t->frac = 99;
        t->overflow = 1;
    }
}

float mode_time_get_ramp(int start, int span) {
    float x = (g_system_mode_time - start) + span;
    float y;
    if (x < 0.0f)
        return 0.0f;
    return ((x / ((float) span)) < 1.0f) ? (x / ((float) span)) : (1.0f);
}
