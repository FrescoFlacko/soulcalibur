/* @unit 8c0294a0-8c0298e0 -round=zero -speed */
#include "game/combat.h"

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
typedef struct { char pad[4]; signed char damage; char pad_5[0x19]; unsigned short attack_code; } AttackData;
extern char k_str_practice_empty[], k_str_attack_high[], k_str_attack_high_catch[], k_str_attack_high_unblockable[], k_str_attack_high_unblockable_down[], k_str_attack_high_down[], k_str_attack_mid[], k_str_attack_mid_catch[], k_str_attack_mid_unblockable[], k_str_attack_mid_down[], k_str_attack_mid_unblockable_down[], k_str_attack_special_mid[], k_str_attack_special_mid_down[], k_str_attack_low[], k_str_attack_low_catch[], k_str_attack_low_unblockable[], k_str_attack_low_unblockable_down[], k_str_attack_low_down[], k_str_attack_down[], k_str_attack_down_catch[], k_str_attack_high_throw[], k_str_attack_mid_throw[], k_str_attack_low_throw[], k_str_attack_down_throw[];

void practice_set_attack_type(Fighter *f, AttackData *key, int hold)
{
    unsigned int side = f->side;
    TextBoard *t = (TextBoard *)&g_battle_mode_work;
    int *kind = &t->kind[side];
    int *line = &t->line[side];
    int *icon = &t->icon[side];
    char **text = &t->text[side];

    *kind = 0xff & key->attack_code;
    *text = k_str_practice_empty;
    *line = 0;
    if (hold == 0) {
        switch (*kind) {
        case 73:
            *text = k_str_attack_high;
            *line = 0;
            *icon = 0;
            if (!key->damage)
                *text = k_str_attack_high_catch;
            break;
        case 65:
            *text = k_str_attack_high_unblockable;
            *line = 4;
            *icon = 0;
            if (!key->damage)
                *text = k_str_attack_high_catch;
            break;
        case 101:
            *text = k_str_attack_high_unblockable_down;
            *line = 4;
            *icon = 0;
            if (!key->damage)
                *text = k_str_attack_high_catch;
            break;
        case 109:
            *text = k_str_attack_high_down;
            *line = 0;
            *icon = 0;
            if (!key->damage)
                *text = k_str_attack_high_catch;
            break;
        case 75:
            *text = k_str_attack_mid;
            *line = 1;
            *line = 1;
            *icon = 1;
            if (!key->damage)
            {
                *text = k_str_attack_mid_catch;
                *text = k_str_attack_mid_catch;
            }
            break;
        case 67:
            *text = k_str_attack_mid_unblockable;
            *line = 4;
            *icon = 1;
            if (!key->damage)
                *text = k_str_attack_mid_catch;
            break;
        case 111:
            *text = k_str_attack_mid_down;
            *line = 1;
            *icon = 1;
            if (!key->damage)
                *text = k_str_attack_mid_catch;
            break;
        case 71:
        case 103:
            *text = k_str_attack_mid_unblockable_down;
            *line = 4;
            *icon = 1;
            if (!key->damage)
                *text = k_str_attack_mid_catch;
            break;
        case 91:
            *text = k_str_attack_special_mid;
            *line = 2;
            *icon = 2;
            if (!key->damage)
                *text = k_str_attack_mid_catch;
            break;
        case 127:
        case 95:
            *text = k_str_attack_special_mid_down;
            *line = 2;
            *icon = 2;
            if (!key->damage)
                *text = k_str_attack_mid_catch;
            break;
        case 27:
            *text = (char *)&k_str_attack_special_mid;
            *line = 2;
            *icon = 2;
            if (!key->damage)
                *text = k_str_attack_mid_catch;
            break;
        case 19:
        case 83:
            *text = k_str_attack_low;
            *line = 3;
            *icon = 3;
            if (!key->damage)
                *text = k_str_attack_low_catch;
            break;
        case 3:
            *text = k_str_attack_low_unblockable;
            *line = 4;
            *icon = 3;
            if (!key->damage)
                *text = k_str_attack_low_catch;
            break;
        case 39:
            *text = k_str_attack_low_unblockable_down;
            *line = 4;
            *icon = 3;
            if (!key->damage)
                *text = k_str_attack_low_catch;
            break;
        case 55:
        case 119:
            *text = k_str_attack_low_down;
            *line = 3;
            *icon = 3;
            if (!key->damage)
                *text = k_str_attack_low_catch;
            break;
        case 36:
            *text = k_str_attack_down;
            *line = 4;
            *icon = 5;
            if (!key->damage)
                *text = k_str_attack_down_catch;
            break;
        case 129:
        case 193:
            *text = k_str_attack_high_catch;
            *line = 4;
            *icon = 0;
            break;
        case 130:
            *text = k_str_attack_low_catch;
            *line = 4;
            *icon = 3;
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
        case 3:
            *text = k_str_attack_low_throw;
            *line = 3;
            break;
        case 5:
            *text = k_str_attack_down_throw;
            *line = 5;
            break;
        }
    }
    if (f->opponent->reaction == 0 && f->control_type == 0)
        t->sum = 0.0f;
}

#pragma inline(practice_set_record_state)
void practice_set_record_state(int n)
{
    g_battle_mode_work.record_state = n;
    g_battle_mode_work.record_time = 0;
}

void practice_menu_start_record(Object *o)
{
    practice_set_record_state(1);
    menu_window_close(o);
    sound_play_se(3, 37, 0, 5);
}
