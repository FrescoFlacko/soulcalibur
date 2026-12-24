/* @unit 8c0294a0-8c0298e0 -round=zero -speed */
/* Practice mode: names the height and kind of an attack. */
#include "game/combat.h"
#include "game/sc_gameplay_defs.h"

extern Select g_battle_mode_work;
extern void sound_play_se(int n0, int n1, int n2, int n3);
extern void menu_window_close(Object *o);
typedef struct {
    char pad[0x214];
    float last, rate, sum;
    int time, info_timer;
    int kind[2], icon[2], line[2];
    char *text[2];
    int hits;
} TextBoard;
typedef struct {
    char pad[4];
    signed char damage;
    char pad_5[0x19];
    unsigned short attack_code;
} AttackData;
extern char k_str_practice_empty[], k_str_attack_high[], k_str_attack_high_catch[],
    k_str_attack_high_unblockable[], k_str_attack_high_unblockable_down[], k_str_attack_high_down[],
    k_str_attack_mid[], k_str_attack_mid_catch[], k_str_attack_mid_unblockable[],
    k_str_attack_mid_down[], k_str_attack_mid_unblockable_down[], k_str_attack_special_mid[],
    k_str_attack_special_mid_down[], k_str_attack_low[], k_str_attack_low_catch[],
    k_str_attack_low_unblockable[], k_str_attack_low_unblockable_down[], k_str_attack_low_down[],
    k_str_attack_down[], k_str_attack_down_catch[], k_str_attack_high_throw[],
    k_str_attack_mid_throw[], k_str_attack_low_throw[], k_str_attack_down_throw[];

#define ATTACK_CODE_BITS 0xff

/* Rows of colours for the text: *line for the name of the attack, *icon for its height. */
#define LINE_LOW 3
#define LINE_SPECIAL 4 /* cannot be guarded, or a catch */
#define LINE_DOWN 5
#define ICON_LOW 3
#define ICON_DOWN 5

/* Names an attack for the information board: its height, whether it can be blocked, whether it hits a fighter on the
 * ground, and whether it is a catch, which does no damage by itself. "hold" set means a throw, which keeps the height
 * of the catch before it. */
void practice_set_attack_type(Fighter *f, AttackData *key, int hold)
{
    unsigned int side = f->side;
    TextBoard *board = (TextBoard *)&g_battle_mode_work;
    int *kind = &board->kind[side];
    int *line = &board->line[side];
    int *icon = &board->icon[side];
    char **text = &board->text[side];

    *kind = ATTACK_CODE_BITS & key->attack_code;
    *text = k_str_practice_empty;
    *line = 0;
    if (hold == 0) {
        switch (*kind) {
        case SC_HEIGHT_HIGH:
            *text = k_str_attack_high;
            *line = 0;
            *icon = 0;
            if (!key->damage)
                *text = k_str_attack_high_catch;
            break;
        case SC_HEIGHT_HIGH_UNBLOCKABLE:
            *text = k_str_attack_high_unblockable;
            *line = LINE_SPECIAL;
            *icon = 0;
            if (!key->damage)
                *text = k_str_attack_high_catch;
            break;
        case SC_HEIGHT_HIGH_UNBLOCKABLE_GROUND:
            *text = k_str_attack_high_unblockable_down;
            *line = LINE_SPECIAL;
            *icon = 0;
            if (!key->damage)
                *text = k_str_attack_high_catch;
            break;
        case SC_HEIGHT_HIGH_GROUND:
            *text = k_str_attack_high_down;
            *line = 0;
            *icon = 0;
            if (!key->damage)
                *text = k_str_attack_high_catch;
            break;
        case SC_HEIGHT_MID:
            *text = k_str_attack_mid;
            *line = 1;
            *line = 1;
            *icon = 1;
            if (!key->damage) {
                *text = k_str_attack_mid_catch;
                *text = k_str_attack_mid_catch;
            }
            break;
        case SC_HEIGHT_MID_UNBLOCKABLE:
            *text = k_str_attack_mid_unblockable;
            *line = LINE_SPECIAL;
            *icon = 1;
            if (!key->damage)
                *text = k_str_attack_mid_catch;
            break;
        case SC_HEIGHT_MID_GROUND:
            *text = k_str_attack_mid_down;
            *line = 1;
            *icon = 1;
            if (!key->damage)
                *text = k_str_attack_mid_catch;
            break;
        case SC_HEIGHT_MID_UNBLOCKABLE_GROUND:
        case SC_HEIGHT_MID_UNBLOCKABLE_GROUND_2:
            *text = k_str_attack_mid_unblockable_down;
            *line = LINE_SPECIAL;
            *icon = 1;
            if (!key->damage)
                *text = k_str_attack_mid_catch;
            break;
        case SC_HEIGHT_SPECIAL_MID:
            *text = k_str_attack_special_mid;
            *line = 2;
            *icon = 2;
            if (!key->damage)
                *text = k_str_attack_mid_catch;
            break;
        case SC_HEIGHT_SPECIAL_MID_GROUND:
        case SC_HEIGHT_SPECIAL_MID_GROUND_2:
            *text = k_str_attack_special_mid_down;
            *line = 2;
            *icon = 2;
            if (!key->damage)
                *text = k_str_attack_mid_catch;
            break;
        case SC_HEIGHT_SPECIAL_MID_NO_AIR:
            *text = (char *)&k_str_attack_special_mid;
            *line = 2;
            *icon = 2;
            if (!key->damage)
                *text = k_str_attack_mid_catch;
            break;
        case SC_HEIGHT_LOW_NO_AIR:
        case SC_HEIGHT_LOW:
            *text = k_str_attack_low;
            *line = LINE_LOW;
            *icon = ICON_LOW;
            if (!key->damage)
                *text = k_str_attack_low_catch;
            break;
        case SC_HEIGHT_LOW_UNBLOCKABLE:
            *text = k_str_attack_low_unblockable;
            *line = LINE_SPECIAL;
            *icon = ICON_LOW;
            if (!key->damage)
                *text = k_str_attack_low_catch;
            break;
        case SC_HEIGHT_LOW_UNBLOCKABLE_GROUND:
            *text = k_str_attack_low_unblockable_down;
            *line = LINE_SPECIAL;
            *icon = ICON_LOW;
            if (!key->damage)
                *text = k_str_attack_low_catch;
            break;
        case SC_HEIGHT_LOW_GROUND_NO_AIR:
        case SC_HEIGHT_LOW_GROUND:
            *text = k_str_attack_low_down;
            *line = LINE_LOW;
            *icon = ICON_LOW;
            if (!key->damage)
                *text = k_str_attack_low_catch;
            break;
        case SC_HEIGHT_GROUND_ONLY:
            *text = k_str_attack_down;
            *line = LINE_SPECIAL;
            *icon = ICON_DOWN;
            if (!key->damage)
                *text = k_str_attack_down_catch;
            break;
        case SC_HEIGHT_HIGH_CATCH:
        case SC_HEIGHT_HIGH_CATCH_2:
            *text = k_str_attack_high_catch;
            *line = LINE_SPECIAL;
            *icon = 0;
            break;
        case SC_HEIGHT_LOW_CATCH:
            *text = k_str_attack_low_catch;
            *line = LINE_SPECIAL;
            *icon = ICON_LOW;
            break;
        }
    } else {
        switch (*icon) {
        case 0:
            *text = k_str_attack_high_throw;
            *line = 0;
            break;
        case 1:
        case 2:
            *text = k_str_attack_mid_throw;
            *line = 1;
            break;
        case ICON_LOW:
            *text = k_str_attack_low_throw;
            *line = LINE_LOW;
            break;
        case ICON_DOWN:
            *text = k_str_attack_down_throw;
            *line = LINE_DOWN;
            break;
        }
    }
    if (f->opponent->reaction == SC_REACTION_NONE && f->control_type == SC_CONTROL_HUMAN)
        board->sum = 0.0f;
}

#pragma inline(practice_set_record_state)
void practice_set_record_state(int state)
{
    g_battle_mode_work.record_state = state;
    g_battle_mode_work.record_time = 0;
}

void practice_menu_start_record(Object *object)
{
    practice_set_record_state(1);
    menu_window_close(object);
    sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, 5);
}
