/* @unit 8c019b00-8c019c20 -round=zero -speed */
#include "game/fighter.h"

typedef struct { short kind; short unk_2; int unk_4; } MoveKind;
extern MoveKind g_attack_kind_table[];
extern GameState g_match;
extern int mission_check_parry_immunity(Fighter *obj);

void fighter_check_guard_impact(Fighter *obj)
{
    Fighter *v0;
    int flag = obj->unk_00C4 & 0x800000;
    int a;
    int b;
    int n;
    Fighter *opp;
    if (!obj->guard_impact_on)
        return;
    if (!obj->opponent->guard_impact_on)
        return;
    if ((g_match.rule == 8) && mission_check_parry_immunity(obj))
        return;
    if (!flag)
        return;
    a = obj->attack_power;
    opp = obj->opponent;
    v0 = opp;
    b = v0->attack_power;
    (void) (&v0);
    if (a > b)
        return;
    if ((a == (-1)) && ((-1) == b))
        return;
    n = 4151;
    switch (obj->incoming_attack_height) {
        case 75:
            n = 4156;
            break;
        case 19:
            n = 4161;
            break;
        case 73:
            break;
    }
    switch ((*(g_attack_kind_table + obj->opponent->attack_swing)).kind) {
        case 1:
            break;
        case 2:
            n += 1;
            break;
        case 8:
            n += 2;
            break;
        case 4:
            n += 3;
            break;
        case 16:
            n += 4;
            break;
    }
    obj->guard_impact_move = n;
}
