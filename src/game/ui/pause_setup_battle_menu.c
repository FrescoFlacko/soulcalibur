/* @unit 8c032640-8c032700 -round=zero -speed */
#include "game/fighter.h"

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
    case 4:
    case 5:
    case 2:
        sys->pause_allowed = 0;
        break;
    case 6:
        sys->pause_menu_type = 1;
        break;
    case 12:
        sys->pause_menu_type = 4;
        break;
    case 8:
        sys->pause_menu_type = 3;
        break;
    case 11:
        sys->pause_menu_type = 2;
        break;
    case 13:
        sys->pause_allowed = 0;
        break;
    }
}
