/* @unit 8c018cc0-8c018e40 -round=zero -speed */
#include "game/fighter.h"

int attack_get_height_class(int code)
{
    switch (code) {
    case 75:
    case 67:
    case 111:
    case 91:
    case 127:
    case 27:
        return 75;
    case 19:
    case 3:
    case 55:
        return 19;
    case 36:
        return 36;
    case 73:
    case 65:
    case 109:
        break;
    }
    return 73;
}

void fighter_latch_incoming_attack(Fighter *obj)
{
    Fighter *opp = obj->opponent;
    int turn;

    obj->incoming_heading = opp->heading;
    turn = opp->heading * 4096.0f;
    obj->incoming_attack_phase = opp->attack_phase;
    obj->incoming_attack_mask = opp->attack_mask;
    obj->step[0] = opp->next_step[0];
    obj->step[1] = opp->next_step[1];
    obj->step[2] = opp->next_step[2];
    obj->step[3] = opp->next_step[3];
    obj->step[4] = opp->next_step[4];
    obj->step[0].angle += turn;
    obj->step[1].angle += turn;
    obj->step[2].angle += turn;
    obj->step[3].angle += turn;
    obj->step[4].angle += turn;
    obj->incoming_attack = opp->attack;
    if (*(int *)obj->incoming_attack) {
        obj->incoming_attack_code = opp->attack_code;
        obj->incoming_attack_height = opp->attack_height;
        obj->incoming_damage = opp->attack_damage;
        obj->hit_sound_count = opp->attack_sound_count;
        obj->hit_sound_variant = opp->attack_sound_variant;
        obj->hit_sound = opp->attack_sound;
    }
}
