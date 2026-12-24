/* @unit 8c032640-8c032700 -round=zero -speed */
/* Picks the pause menu for the rules of a fight; survival and time attack cannot pause. */
#include "game/fighter.h"
#include "game/sc_ui_defs.h"

void pause_setup_noop_stub(void)
{
}
extern System g_system;
extern GameState g_match;
extern int g_pause_menu_type;

void pause_setup_battle_menu(void)
{
    System *sys = &g_system;

    sys->pause_allowed = 1;
    sys->pause_menu_type = 0;
    g_pause_menu_type = 0;
    switch (g_match.rule) {
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
    case SC_RULE_TIME_ATTACK:
        sys->pause_allowed = 0;
        break;
    case SC_RULE_PRACTICE:
        sys->pause_menu_type = 1;
        break;
    case SC_RULE_BATTLE_THEATER:
        sys->pause_menu_type = 4;
        break;
    case SC_RULE_MISSION:
        sys->pause_menu_type = 3;
        break;
    case SC_RULE_EXHIBITION_THEATER:
        sys->pause_menu_type = 2;
        break;
    case SC_RULE_CHARACTER_PROFILES:
        sys->pause_allowed = 0;
        break;
    }
}
