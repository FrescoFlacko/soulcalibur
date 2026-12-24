/* @unit 8c032700-8c032800 -round=zero -speed */
/* Picks the pause menu of the character select and of the stage monitor. */
#include "game/fighter.h"
#include "game/sc_ui_defs.h"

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
    case SC_RULE_VERSUS:
        sys->pause_menu_type = 7;
        g_pause_menu_type = 1;
        break;
    case SC_RULE_TEAM_BATTLE:
        sys->pause_menu_type = 9;
        break;
    case SC_RULE_SURVIVAL:
    case SC_RULE_EXTRA_SURVIVAL:
        sys->pause_menu_type = 10;
        break;
    case SC_RULE_TIME_ATTACK:
    case SC_RULE_PRACTICE:
        sys->pause_menu_type = 11;
        break;
    case SC_RULE_CHARACTER_PROFILES:
        sys->pause_menu_type = 16;
        break;
    case SC_RULE_EXHIBITION_THEATER:
        sys->pause_menu_type = 12;
        break;
    case SC_RULE_MISSION:
        sys->pause_menu_type = 13;
        break;
    case SC_RULE_OPENING_DIRECTION:
        sys->pause_menu_type = 15;
        break;
    case SC_RULE_BATTLE_THEATER:
        sys->pause_menu_type = 14;
        break;
    }
}

void pause_setup_stage_monitor_menu(void)
{
    System *sys = &g_system;

    switch (sys->mode) {
    case SC_MODE_STAGE_MONITOR_INIT:
        sys->pause_menu_type = 19;
        break;
    }
}

int menu_open_system_menu(void)
{
    return menu_window_open(g_system_menu_window, 0, -1, &g_system.unk_0030);
}
