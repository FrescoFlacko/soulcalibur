/* @unit 8c035620-8c035740 -round=zero -speed */
#include "game/fighter.h"

extern int g_work_ram;
extern int character_is_unlocked();
extern int stage_is_unlocked();
extern int theater_is_demo_unlocked();
extern int gallery_check_always_true(void);
extern int save_is_weapon_select_unlocked(void);
extern int save_is_metal_mode_unlocked(void);
extern int gallery_all_cards_owned(void);
extern int mission_all_unlocked(void);
extern int mission_all_cleared(void);
extern void scroll_load_numbered_picture();
extern void menu_init_main();

void menu_load_title_background(void)
{
    int a = character_is_unlocked(19) && character_is_unlocked(16);
    int b = stage_is_unlocked(14);
    int c = theater_is_demo_unlocked(16);
    int d = gallery_check_always_true();
    int e = save_is_weapon_select_unlocked() && save_is_metal_mode_unlocked();
    int f = gallery_all_cards_owned() && mission_all_unlocked();
    int g = mission_all_cleared();
    int n;

    if (a && b && c && d && e && f) {
        if (g)
            n = 3;
        else
            n = 2;
    } else if (a) {
        n = 1;
    } else {
        n = 0;
    }
    scroll_load_numbered_picture(g_work_ram, n);
}

void menu_prepare_title(void)
{
    menu_load_title_background();
    menu_init_main(1);
}
