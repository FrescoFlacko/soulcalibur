/* @unit 8c035860-8c035a80 -round=zero -speed */
#include "game/fighter.h"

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

int menu_main_update(void)
{
    System *sys;
    GameState *gs;
    Fighter *f;
    int r;

    menu_draw_copyright(1);
    sys = &g_system;
    r = menu_update_main(sys->mode_time >= 10);
    f = &g_fighters[g_match.menu_side];
    input_set_active_pad(f);
    switch (gs = &g_match, r) {
    case 0:
        mode_set_return_mode(14);
        break;
    case 18:
        break;
    case 19:
        gs->menu_fighter = f;
        mode_init_battle(f);
        fighter_clear_win_streak(&g_fighters[0]);
        fighter_clear_win_streak(&g_fighters[1]);
        return 1;
    case 1:
        gs->rule = 1;
        mode_player_join(f);
        break;
    case 2:
        gs->rule = 3;
        mode_player_join(f);
        break;
    case 3:
        gs->rule = 7;
        mode_player_join(f);
        break;
    case 4:
    case 5:
        gs->rule = 2;
        mode_player_join(f);
        break;
    case 6:
        gs->rule = 4;
        mode_player_join(f);
        break;
    case 7:
        gs->rule = 5;
        mode_player_join(f);
        break;
    case 8:
        gs->rule = 8;
        mode_player_join(f);
        break;
    case 16:
        mode_player_join(f);
        gs->rule = 9;
        break;
    case 15:
        gs->rule = 6;
        mode_player_join(f);
        break;
    case 10:
        gs->rule = 12;
        mode_player_join(f);
        break;
    case 11:
        gs->rule = 11;
        mode_player_join(&g_fighters[0]);
        input_assign_pads(f->side);
        break;
    case 14:
        gs->rule = 13;
        mode_player_join(&g_fighters[0]);
        input_assign_pads(f->side);
        break;
    case 12:
        gs->rule = 15;
        mode_player_join(&g_fighters[0]);
        input_assign_pads(f->side);
        sys->settings_changed = 1;
        break;
    case 13:
        gs->rule = 14;
        mode_player_join(&g_fighters[0]);
        input_assign_pads(f->side);
        break;
    case 17:
        mode_set_return_mode(48);
        return 0;
    case 9:
        f->control_type = 0;
        mode_set_return_mode(60);
        file_queue_abort();
        sys->busy[0] = 0;
        sys->load_end = archive_read_file(8, 0, 0, ALIGN32(g_work_ram), 0, &sys->busy[0]);
        break;
    }
    return 0;
}
