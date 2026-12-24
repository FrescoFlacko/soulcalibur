/* @unit 8c035860-8c035a80 -round=zero -speed */
/* Runs the main menu; the item chosen sets the rules of the fight or the next mode. */
#include "game/fighter.h"
#include "game/sc_ui_defs.h"

extern System g_system;
extern GameState g_match;
extern Fighter g_fighters[2];
extern int g_work_ram;
#define ALIGN32(x) ((x) + 31 & -32)
extern void menu_draw_copyright();
extern int menu_update_main();
extern void input_set_active_pad();
extern void mode_set_return_mode();
extern void mode_init_battle();
extern void fighter_clear_win_streak();
extern void mode_player_join();
extern void input_assign_pads();
extern void file_queue_abort(void);
extern int archive_read_file();

/* Runs the main menu for one frame. menu_update_main() returns the number of the item chosen this frame, which
 * sets the rule of the fight or the mode to go to. It returns SC_MENU_CONFIRMING for a while, then
 * SC_MENU_CONFIRMED; then the fight is set up and this returns 1. */
int menu_main_update(void)
{
    System *sys;
    GameState *match;
    Fighter *player;
    int choice;

    menu_draw_copyright(1);
    sys = &g_system;
    choice = menu_update_main(sys->mode_time >= 10);
    player = &g_fighters[g_match.menu_side];
    input_set_active_pad(player);
    switch (match = &g_match, choice) {
    case SC_MENU_NOTHING:
        mode_set_return_mode(SC_MODE_CHARACTER_SELECT_INIT);
        break;
    case SC_MENU_CONFIRMING:
        break;
    case SC_MENU_CONFIRMED:
        match->menu_fighter = player;
        mode_init_battle(player);
        fighter_clear_win_streak(&g_fighters[0]);
        fighter_clear_win_streak(&g_fighters[1]);
        return 1;
    case SC_MENU_ARCADE:
        match->rule = SC_RULE_ARCADE;
        mode_player_join(player);
        break;
    case SC_MENU_VERSUS:
        match->rule = SC_RULE_VERSUS;
        mode_player_join(player);
        break;
    case SC_MENU_TEAM_BATTLE:
        match->rule = SC_RULE_TEAM_BATTLE;
        mode_player_join(player);
        break;
    case SC_MENU_TIME_ATTACK:
    case SC_MENU_TIME_ATTACK_2:
        match->rule = SC_RULE_TIME_ATTACK;
        mode_player_join(player);
        break;
    case SC_MENU_SURVIVAL:
        match->rule = SC_RULE_SURVIVAL;
        mode_player_join(player);
        break;
    case SC_MENU_EXTRA_SURVIVAL:
        match->rule = SC_RULE_EXTRA_SURVIVAL;
        mode_player_join(player);
        break;
    case SC_MENU_MISSION:
        match->rule = SC_RULE_MISSION;
        mode_player_join(player);
        break;
    case SC_MENU_MOTION_MONITOR:
        mode_player_join(player);
        match->rule = SC_RULE_MOTION_MONITOR;
        break;
    case SC_MENU_PRACTICE:
        match->rule = SC_RULE_PRACTICE;
        mode_player_join(player);
        break;
    case SC_MENU_BATTLE_THEATER:
        match->rule = SC_RULE_BATTLE_THEATER;
        mode_player_join(player);
        break;
    case SC_MENU_EXHIBITION:
        match->rule = SC_RULE_EXHIBITION_THEATER;
        mode_player_join(&g_fighters[0]);
        input_assign_pads(player->side);
        break;
    case SC_MENU_PROFILES:
        match->rule = SC_RULE_CHARACTER_PROFILES;
        mode_player_join(&g_fighters[0]);
        input_assign_pads(player->side);
        break;
    case SC_MENU_OPENING:
        match->rule = SC_RULE_OPENING_DIRECTION;
        mode_player_join(&g_fighters[0]);
        input_assign_pads(player->side);
        sys->settings_changed = 1;
        break;
    case SC_MENU_ENDINGS:
        match->rule = SC_RULE_ENDING_THEATER;
        mode_player_join(&g_fighters[0]);
        input_assign_pads(player->side);
        break;
    case SC_MENU_OPTIONS:
        mode_set_return_mode(SC_MODE_OPTION_INIT);
        return 0;
    case SC_MENU_GALLERY:
        player->control_type = SC_CONTROL_HUMAN;
        mode_set_return_mode(SC_MODE_GALLERY_INIT);
        file_queue_abort();
        sys->busy[0] = 0;
        sys->load_end = archive_read_file(8, 0, 0, ALIGN32(g_work_ram), 0, &sys->busy[0]);
        break;
    }
    return 0;
}
