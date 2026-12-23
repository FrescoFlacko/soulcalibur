/* @unit 8c035800-8c035860 -round=zero -speed */
#include "game/fighter.h"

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
    int n;

    switch (g_system.previous_main_mode) {
    case 9:
        n = 0;
        break;
    default:
        n = 1;
        fade_start(5, 30);
        break;
    }
    menu_init_main(n);
    screen_wipe_stop();
    screen_set_visible(1);
    menu_draw_copyright(1);
    select_load_data_start(g_work_ram);
}
