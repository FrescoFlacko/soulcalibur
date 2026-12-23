/* @unit 8c036c20-8c036da0 -round=zero -speed */
#include "game/fighter.h"

extern System g_system;
extern GameState g_match;
extern Fighter g_fighters[2];
extern int rand(void);
extern int costume_get_count(int id);
extern int g_demo_match_count;
extern int g_demo_fighter_index;
extern int g_demo_costume_counter;
#define RANDOM(n) ((int)((float)(rand() & 0x7fff) * ((float)(n) / 32768.0f)))
extern int character_get_id_for_demo();
extern int character_is_unlocked_for_demo();
extern int costume_pick_random();
extern int stage_get_character_home();
extern void mode_change();
extern void mode_set_return_mode();

void demo_pick_fighters(void)
{
    Fighter *a = &g_fighters[0];
    Fighter *b = &g_fighters[1];
    int id = -1;
    int x;

    do {
        x = character_get_id_for_demo(g_demo_fighter_index);
        if (character_is_unlocked_for_demo(x) == 1)
            id = x;
        g_demo_fighter_index++;
        if (g_demo_fighter_index > 19) {
            g_demo_fighter_index = 0;
            g_demo_costume_counter++;
        }
    } while (id == -1);
    a->character = id;
    a->costume = g_demo_costume_counter % costume_get_count(id);
    a->weapon_variant = a->costume & 1;
    id = -1;
    do {
        x = character_get_id_for_demo(RANDOM(19));
        if (character_is_unlocked_for_demo(x) == 1 && x != a->character)
            id = x;
    } while (id == -1);
    b->character = id;
    b->costume = costume_pick_random(b);
    b->weapon_variant = b->costume & 1;
    g_match.stage_id = stage_get_character_home(a->character);
    g_demo_match_count++;
    g_system.demo_kind = 1;
    mode_change(16);
    mode_set_return_mode(20);
}
