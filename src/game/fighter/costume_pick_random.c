/* @unit 8c01dc80-8c01df60 -round=zero -speed */
/* Random costumes and stages, and what the player has unlocked of them. */
#include "game/combat.h"
#include "game/sc_gameplay_defs.h"

extern int rand(void);
extern signed char g_character_select_order[];
extern unsigned short g_unlock_reward_table[];
extern int g_random_stage_count_table[];
extern signed char g_random_stage_candidates[];
extern signed char *g_random_stage_list_table[];
extern int save_count_cleared_characters(void);
extern int save_has_extra_costume(void);
extern int save_is_stage_unlocked(int id);
int costume_get_count(int c);
#define RANDOM(n) ((int)((float)(rand() & 0x7fff) * (float)(n) * (1.0f / 32768.0f)))

int costume_pick_random(Fighter *f)
{
    register Fighter *opp = f->opponent;
    int mine = f->character.i_5C30;
    int theirs = opp->character.i_5C30;
    register int pick;
    int count = costume_get_count(mine);

    do {
        pick = RANDOM(count);
        if (mine != theirs)
            break;
    } while (opp->costume == pick);
    return pick;
}

#define COSTUMES_WITH_EXTRA 3
#define WEAPON_VARIANT_START 3
#define UNLOCK_STEPS 20
#define ALL_UNLOCKED_FLAG 0x8000
#define STAGE_CHOICES 22

int costume_get_count(int character)
{
    int count = 2;

    switch (character) {
    case SC_CHAR_INFERNO:
        break;
    default:
        if (save_has_extra_costume())
            count = COSTUMES_WITH_EXTRA;
        break;
    }
    return count;
}

int costume_get_weapon_variant(Fighter *f)
{
    if (f->character.i_5C30 == SC_CHAR_EDGE_MASTER)
        return WEAPON_VARIANT_START;
    return f->costume & 1;
}

int character_get_id_for_demo(int i)
{
    return g_character_select_order[i];
}

static int unlock_move(int i)
{
    int k = i > UNLOCK_STEPS ? UNLOCK_STEPS : i;

    return g_unlock_reward_table[k];
}

int stage_is_unlocked(int id)
{
    int cleared = save_count_cleared_characters() < UNLOCK_STEPS ? save_count_cleared_characters()
                                                                 : UNLOCK_STEPS;
    int i;

    switch (id) {
    case SC_CHAR_HWANG:
    case SC_CHAR_KILIK:
    case SC_CHAR_XIANGHUA:
        id |= ALL_UNLOCKED_FLAG;
        for (i = 0; i <= cleared; i++) {
            if (unlock_move(i) == id)
                return 1;
        }
        break;
    case SC_CHAR_ROCK:
    case SC_CHAR_LIZARDMAN:
    case SC_CHAR_EDGE_MASTER:
    case SC_CHAR_NIGHTMARE:
    case SC_CHAR_ASTAROTH:
    case SC_CHAR_INFERNO:
    case SC_CHAR_CERVANTES:
    case SC_CHAR_MAXI_TWO_NUNCHAKU:
    case 22:
        return save_is_stage_unlocked(id);
    case SC_CHAR_MITSURUGI:
    case SC_CHAR_SEUNG_MINA:
    case SC_CHAR_TAKI:
    case SC_CHAR_MAXI:
    case SC_CHAR_VOLDO:
    case SC_CHAR_SOPHITIA:
    case SC_CHAR_SIEGFRIED:
    case SC_CHAR_ARTHUR:
    case SC_CHAR_IVY:
    case SC_CHAR_YOSHIMITSU:
        return 1;
    }
    return 0;
}

int stage_pick_random(int row)
{
    int count = g_random_stage_count_table[row];
    signed char *list = g_random_stage_list_table[row];

    if (row == 0) {
        signed char *p = g_random_stage_candidates;
        signed char *next = list;
        int i;

        for (i = 0; i < STAGE_CHOICES; i++, p++) {
            if (stage_is_unlocked(*p)) {
                *next++ = *p;
                count++;
            }
        }
    }
    return list[RANDOM(count)];
}
