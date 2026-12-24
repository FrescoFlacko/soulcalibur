/* @unit 8c0197a0-8c0198a0 -round=zero -speed */
/* Picks and starts the fall move that fits the direction of the last attack. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

extern void fighter_play_sound(Fighter *obj, int n);
extern void fighter_start_move(Fighter *obj, int n);

#define SOUND_KO_CRY 54

/* Common moves: the falls after the last blow, named by how the attack swung. */
#define FALL_LYING_FACE_UP 4171
#define FALL_LYING_FACE_DOWN 4172
#define FALL_STRAIGHT 4170
#define FALL_HORIZONTAL_A 4166
#define FALL_HORIZONTAL_B 4167
#define FALL_VERTICAL_B 4168
#define FALL_VERTICAL_A 4169

void fighter_start_ko_fall(Fighter *obj)
{
    unsigned int dir;
    int move;

    fighter_play_sound(obj, SOUND_KO_CRY);
    if (obj->air_flags || obj->throw_role || !obj->reaction)
        return;
    if (obj->lying) {
        if (obj->lying_side >= 0)
            move = FALL_LYING_FACE_UP;
        else
            move = FALL_LYING_FACE_DOWN;
    } else {
        dir = obj->opponent->attack_swing;
        if (obj->back_turned) {
            unsigned int up = (dir & 1) << 1;
            unsigned int down = (dir & 2) >> 1;

            dir = (dir & ~3) | up | down;
        }
        if (dir & SC_SWING_STRAIGHT)
            move = FALL_STRAIGHT;
        else if (dir & 1)
            move = FALL_HORIZONTAL_A;
        else if (dir & 2)
            move = FALL_HORIZONTAL_B;
        else if (dir & SC_SWING_VERTICAL_B)
            move = FALL_VERTICAL_B;
        else
            move = FALL_VERTICAL_A;
    }
    fighter_start_move(obj, move);
}
