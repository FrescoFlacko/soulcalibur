/* @unit 8c01dc80-8c01df60 -round=zero -speed */
#include "game/combat.h"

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
    register int r;
    int n = costume_get_count(mine);

    do {
        r = RANDOM(n);
        if (mine != theirs)
            break;
    } while (opp->costume == r);
    return r;
}

int costume_get_count(int c)
{
    int n = 2;

    switch (c) {
    case 19:
        break;
    default:
        if (save_has_extra_costume())
            n = 3;
        break;
    }
    return n;
}

int costume_get_weapon_variant(Fighter *f)
{
    if (f->character.i_5C30 == 16)
        return 3;
    return f->costume & 1;
}

int character_get_id_for_demo(int i)
{
    return g_character_select_order[i];
}

static int unlock_move(int i)
{
    int k = i > 20 ? 20 : i;

    return g_unlock_reward_table[k];
}

int stage_is_unlocked(int id)
{
    int n = save_count_cleared_characters() < 20 ? save_count_cleared_characters() : 20;
    int i;

    switch (id) {
    case 9:
    case 12:
    case 13:
        id |= 0x8000;
        for (i = 0; i <= n; i++) {
            if (unlock_move(i) == id)
                return 1;
        }
        break;
    case 8:
    case 14:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
        return save_is_stage_unlocked(id);
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 10:
    case 11:
    case 15:
        return 1;
    }
    return 0;
}

int stage_pick_random(int row)
{
    int n = g_random_stage_count_table[row];
    signed char *list = g_random_stage_list_table[row];

    if (row == 0) {
        signed char *p = g_random_stage_candidates;
        signed char *q = list;
        int i;

        for (i = 0; i < 22; i++, p++) {
            if (stage_is_unlocked(*p)) {
                *q++ = *p;
                n++;
            }
        }
    }
    return list[RANDOM(n)];
}
