/* @unit 8c0197a0-8c0198a0 -round=zero -speed */
#include "game/fighter.h"

extern void fighter_play_sound(Fighter *obj, int n);
extern void fighter_start_move(Fighter *obj, int n);

void fighter_start_ko_fall(Fighter *obj)
{
    unsigned int dir;
    int n;

    fighter_play_sound(obj, 54);
    if (obj->air_flags || obj->throw_role || !obj->reaction)
        return;
    if (obj->lying) {
        if (obj->lying_side >= 0)
            n = 4171;
        else
            n = 4172;
    } else {
        dir = obj->opponent->attack_swing;
        if (obj->back_turned)
        {
            unsigned int up = (dir & 1) << 1;
            unsigned int down = (dir & 2) >> 1;

            dir = (dir & ~3) | up | down;
        }
        if (dir & 16)
            n = 4170;
        else if (dir & 1)
            n = 4166;
        else if (dir & 2)
            n = 4167;
        else if (dir & 8)
            n = 4168;
        else
            n = 4169;
    }
    fighter_start_move(obj, n);
}
