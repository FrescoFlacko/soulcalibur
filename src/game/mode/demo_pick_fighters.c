/* @unit 8c036c20-8c036da0 -round=zero -speed */
/* Picks the two fighters of an attract fight. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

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

#define LAST_DEMO_FIGHTER 19
#define DEMO_CHARACTERS 19

void demo_pick_fighters(void)
{
    Fighter *first = &g_fighters[0];
    Fighter *second = &g_fighters[1];
    int id = -1;
    int x;

    do {
        x = character_get_id_for_demo(g_demo_fighter_index);
        if (character_is_unlocked_for_demo(x) == 1)
            id = x;
        g_demo_fighter_index++;
        if (g_demo_fighter_index > LAST_DEMO_FIGHTER) {
            g_demo_fighter_index = 0;
            g_demo_costume_counter++;
        }
    } while (id == -1);
    first->character = id;
    first->costume = g_demo_costume_counter % costume_get_count(id);
    first->weapon_variant = first->costume & 1;
    id = -1;
    do {
        x = character_get_id_for_demo(RANDOM(DEMO_CHARACTERS));
        if (character_is_unlocked_for_demo(x) == 1 && x != first->character)
            id = x;
    } while (id == -1);
    second->character = id;
    second->costume = costume_pick_random(second);
    second->weapon_variant = second->costume & 1;
    g_match.stage_id = stage_get_character_home(first->character);
    g_demo_match_count++;
    g_system.demo_kind = SC_DEMO_BATTLE;
    mode_change(SC_MODE_DATA_READ_INIT);
    mode_set_return_mode(SC_MODE_DEMO_INIT);
}
