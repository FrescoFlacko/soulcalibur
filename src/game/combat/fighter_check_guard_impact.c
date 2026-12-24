/* @unit 8c019b00-8c019c20 -round=zero -speed */
/* Guard impact: when both fighters have their guard impact window open and their weapons meet, the one whose
   attack is not the stronger gets the recoil move for the attack's height and swing. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    short kind;
    short unk_2;
    int unk_4;
} MoveKind;
extern MoveKind g_attack_kind_table[];
extern GameState g_match;
extern int mission_check_parry_immunity(Fighter *obj);

#define CONTACT_WEAPONS_MET 0x800000

/* Recoil moves, five for each height. */
#define RECOIL_HIGH 4151
#define RECOIL_MID 4156
#define RECOIL_LOW 4161

/* Offsets in a group of five, by how the attack swung. */
#define RECOIL_VERTICAL_A 3
#define RECOIL_STRAIGHT 4

void fighter_check_guard_impact(Fighter *f)
{
    Fighter *opp_ref;
    int weapons_met = f->unk_00C4 & CONTACT_WEAPONS_MET;
    int own_power;
    int opp_power;
    int move;
    Fighter *opp;
    if (!f->guard_impact_on)
        return;
    if (!f->opponent->guard_impact_on)
        return;
    if ((g_match.rule == SC_RULE_MISSION) && mission_check_parry_immunity(f))
        return;
    if (!weapons_met)
        return;
    own_power = f->attack_power;
    opp = f->opponent;
    opp_ref = opp;
    opp_power = opp_ref->attack_power;
    (void)(&opp_ref);
    if (own_power > opp_power)
        return;
    if ((own_power == (-1)) && ((-1) == opp_power))
        return;
    move = RECOIL_HIGH;
    switch (f->incoming_attack_height) {
    case SC_HEIGHT_MID:
        move = RECOIL_MID;
        break;
    case SC_HEIGHT_LOW_NO_AIR:
        move = RECOIL_LOW;
        break;
    case SC_HEIGHT_HIGH:
        break;
    }
    switch ((*(g_attack_kind_table + f->opponent->attack_swing)).kind) {
    case 1:
        break;
    case 2:
        move += 1;
        break;
    case SC_SWING_VERTICAL_B:
        move += 2;
        break;
    case SC_SWING_VERTICAL_A:
        move += RECOIL_VERTICAL_A;
        break;
    case SC_SWING_STRAIGHT:
        move += RECOIL_STRAIGHT;
        break;
    }
    f->guard_impact_move = move;
}
