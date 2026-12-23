/* @unit 8c032700-8c032800 -round=zero -speed */
#include "game/fighter.h"

extern System g_system;
extern GameState g_match;
extern int g_pause_menu_type;
extern int g_system_menu_window[];
extern int menu_window_open(int *table, int a, int b, int *parent);

void pause_setup_select_menu(void)
{
    System *sys = &g_system;

    sys->pause_allowed = 1;
    sys->pause_menu_type = 6;
    g_pause_menu_type = 0;
    switch (g_match.rule) {
    case 3:
        sys->pause_menu_type = 7;
        g_pause_menu_type = 1;
        break;
    case 7:
        sys->pause_menu_type = 9;
        break;
    case 4:
    case 5:
        sys->pause_menu_type = 10;
        break;
    case 2:
    case 6:
        sys->pause_menu_type = 11;
        break;
    case 13:
        sys->pause_menu_type = 16;
        break;
    case 11:
        sys->pause_menu_type = 12;
        break;
    case 8:
        sys->pause_menu_type = 13;
        break;
    case 15:
        sys->pause_menu_type = 15;
        break;
    case 12:
        sys->pause_menu_type = 14;
        break;
    }
}

void pause_setup_stage_monitor_menu(void)
{
    System *sys = &g_system;

    switch (sys->mode) {
    case 28:
        sys->pause_menu_type = 19;
        break;
    }
}

int menu_open_system_menu(void)
{
    return menu_window_open(g_system_menu_window, 0, -1, &g_system.unk_0030);
}
