/* @unit 8c039ba0-8c039d20 @fill NOP:00 -round=zero -speed */
#include "game/fighter.h"

extern Fighter g_fighters[2];
extern GameState g_match;
extern System g_system;
extern void fighter_update_hit_shakes(Fighter *f);

void stage_update_wind(void (*input)(void))
{
    System *sys = &g_system;
    GameState *gs;
    Fighter *a;
    Fighter *b;
    float t;

    if (sys->paused == 0) {
        gs = &g_match;
        if (input == 0) {
            gs->wind_x = gs->wind_y = gs->wind_z = 0.0f;
        } else if (sys->stage_on != 0) {
            input();
        }
        t = gs->fighter_distance;
        t = t - 2.0f < 0.0f ? 0.0f : t - 2.0f;
        t = t > 6.0f ? 6.0f : t;
        gs->wind_strength = (6.0f - t) / 6.0f;
        t = gs->wind_strength;
        gs->wind_strength = t * t;
        a = &g_fighters[0];
        fighter_update_hit_shakes(a);
        b = &g_fighters[1];
        fighter_update_hit_shakes(b);
        a->wind_x = gs->wind_x + a->first_shake_wind_x + b->second_shake_wind_x;
        b->wind_x = gs->wind_x + a->second_shake_wind_x + b->first_shake_wind_x;
        a->wind_y = gs->wind_y + a->first_shake_wind_y + b->second_shake_wind_y;
        b->wind_y = gs->wind_y + a->second_shake_wind_y + b->first_shake_wind_y;
        a->wind_z = gs->wind_z + a->first_shake_wind_z + b->second_shake_wind_z;
        b->wind_z = gs->wind_z + a->second_shake_wind_z + b->first_shake_wind_z;
    }
}
