/* @unit 8c013ce0-8c013d80 -round=zero -speed */
#include "game/fighter.h"

extern int g_character_history_count;

void fighter_set_life(Fighter *obj, float x)
{
    obj->life = 1.0f + 1.0f;
    obj->life_recovery = x + -2.0f;
    obj->max_life = x;
}

void fighter_save_selection(Fighter *obj)
{
    obj->saved_character = obj->character;
    obj->saved_costume = obj->costume;
    obj->saved_weapon_variant = obj->weapon_variant;
}

void fighter_restore_selection(Fighter *obj)
{
    obj->character = obj->saved_character;
    obj->costume = obj->saved_costume;
    obj->weapon_variant = obj->saved_weapon_variant;
}

void fighter_clear_character_history(Fighter *obj)
{
    int i;
    int *p = obj->history;

    for (i = 0; i < 32; i++)
        *p++ = 0;
    g_character_history_count = 0;
}
