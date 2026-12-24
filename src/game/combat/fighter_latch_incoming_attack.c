/* @unit 8c018cc0-8c018e40 -round=zero -speed */
/* Copies the opponent's attack into the defender before hits are judged. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

int attack_get_height_class(int code)
{
    switch (code) {
    case SC_HEIGHT_MID:
    case SC_HEIGHT_MID_UNBLOCKABLE:
    case SC_HEIGHT_MID_GROUND:
    case SC_HEIGHT_SPECIAL_MID:
    case SC_HEIGHT_SPECIAL_MID_GROUND:
    case SC_HEIGHT_SPECIAL_MID_NO_AIR:
        return SC_HEIGHT_MID;
    case SC_HEIGHT_LOW_NO_AIR:
    case SC_HEIGHT_LOW_UNBLOCKABLE:
    case SC_HEIGHT_LOW_GROUND_NO_AIR:
        return SC_HEIGHT_LOW_NO_AIR;
    case SC_HEIGHT_GROUND_ONLY:
        return SC_HEIGHT_GROUND_ONLY;
    case SC_HEIGHT_HIGH:
    case SC_HEIGHT_HIGH_UNBLOCKABLE:
    case SC_HEIGHT_HIGH_GROUND:
        break;
    }
    return SC_HEIGHT_HIGH;
}

void fighter_latch_incoming_attack(Fighter *f)
{
    Fighter *opp = f->opponent;
    int opp_turn;

    f->incoming_heading = opp->heading;
    opp_turn = opp->heading * SC_FIXED_ONE;
    f->incoming_attack_phase = opp->attack_phase;
    f->incoming_attack_mask = opp->attack_mask;
    f->step[0] = opp->next_step[0];
    f->step[1] = opp->next_step[1];
    f->step[2] = opp->next_step[2];
    f->step[3] = opp->next_step[3];
    f->step[4] = opp->next_step[4];
    f->step[0].angle += opp_turn;
    f->step[1].angle += opp_turn;
    f->step[2].angle += opp_turn;
    f->step[3].angle += opp_turn;
    f->step[4].angle += opp_turn;
    f->incoming_attack = opp->attack;
    if (*(int *)f->incoming_attack) {
        f->incoming_attack_code = opp->attack_code;
        f->incoming_attack_height = opp->attack_height;
        f->incoming_damage = opp->attack_damage;
        f->hit_sound_count = opp->attack_sound_count;
        f->hit_sound_variant = opp->attack_sound_variant;
        f->hit_sound = opp->attack_sound;
    }
}
