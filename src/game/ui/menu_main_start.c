/* @unit 8c035800-8c035860 -round=zero -speed */
/* Starts the main menu. */
#include "game/fighter.h"
#include "game/sc_ui_defs.h"

extern System g_system;
extern int g_work_ram;
extern void fade_start();
extern void menu_init_main();
extern void screen_wipe_stop(void);
extern void screen_set_visible();
extern void menu_draw_copyright();
extern void select_load_data_start();

void menu_main_start(void)
{
    int mode;

    switch (g_system.previous_main_mode) {
    case SC_MODE_TITLE:
        mode = 0;
        break;
    default:
        mode = 1;
        fade_start(SC_FADE_FROM_BLACK, 30);
        break;
    }
    menu_init_main(mode);
    screen_wipe_stop();
    screen_set_visible(1);
    menu_draw_copyright(1);
    select_load_data_start(g_work_ram);
}
