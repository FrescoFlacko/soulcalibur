/* @unit 8c039ba0-8c039d20 @fill NOP:00 -round=zero -speed */
/* Runs the stage's wind and adds up the wind on each fighter. */
#include "game/fighter.h"

extern Fighter g_fighters[2];
extern GameState g_match;
extern System g_system;
extern void fighter_update_hit_shakes(Fighter *f);

#define WIND_STRENGTH_OFFSET 6.0f
#define WIND_STRENGTH_DIVISOR 6.0f

void stage_update_wind(void (*input)(void))
{
    System *sys = &g_system;
    GameState *game;
    Fighter *a;
    Fighter *b;
    float t;

    if (sys->paused == 0) {
        game = &g_match;
        if (input == 0) {
            game->wind_x = game->wind_y = game->wind_z = 0.0f;
        } else if (sys->stage_on != 0) {
            input();
        }
        t = game->fighter_distance;
        t = t - 2.0f < 0.0f ? 0.0f : t - 2.0f;
        t = t > 6.0f ? 6.0f : t;
        game->wind_strength = (WIND_STRENGTH_OFFSET - t) / WIND_STRENGTH_DIVISOR;
        t = game->wind_strength;
        game->wind_strength = t * t;
        a = &g_fighters[0];
        fighter_update_hit_shakes(a);
        b = &g_fighters[1];
        fighter_update_hit_shakes(b);
        a->wind_x = game->wind_x + a->first_shake_wind_x + b->second_shake_wind_x;
        b->wind_x = game->wind_x + a->second_shake_wind_x + b->first_shake_wind_x;
        a->wind_y = game->wind_y + a->first_shake_wind_y + b->second_shake_wind_y;
        b->wind_y = game->wind_y + a->second_shake_wind_y + b->first_shake_wind_y;
        a->wind_z = game->wind_z + a->first_shake_wind_z + b->second_shake_wind_z;
        b->wind_z = game->wind_z + a->second_shake_wind_z + b->first_shake_wind_z;
    }
}
