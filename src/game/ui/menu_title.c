/* @unit 8c035740-8c035800 -round=zero -speed */
#include "game/fighter.h"

extern System g_system;
extern void game_reset_session(void);
extern void scroll_draw(void);
extern void fade_start();
extern void bgm_apply_fx_program();
extern void sound_play_announcer();
extern void menu_draw_copyright();

void menu_title_start(void)
{
    game_reset_session();
    scroll_draw();
    switch (g_system.previous_main_mode) {
    case 23:
    case 55:
        fade_start(7, 40);
        break;
    default:
        fade_start(5, 40);
        break;
    }
}

int menu_title_update(void)
{
    System *sys = &g_system;

    if (sys->mode_time == 20)
        bgm_apply_fx_program(0);
    if (sys->mode_time == 60)
        sound_play_announcer(60);
    menu_draw_copyright(1);
    return sys->mode_time > 300;
}
