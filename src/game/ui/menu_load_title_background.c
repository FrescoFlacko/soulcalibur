/* @unit 8c035620-8c035740 -round=zero -speed */
/* Picks one of four title pictures by how much the player has unlocked. */
#include "game/fighter.h"
#include "game/sc_ui_defs.h"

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
    int characters_done =
        character_is_unlocked(SC_CHAR_INFERNO) && character_is_unlocked(SC_CHAR_EDGE_MASTER);
    int stages_done = stage_is_unlocked(SC_STAGE_CHAOS);
    int theater_done = theater_is_demo_unlocked(16);
    int gallery_done = gallery_check_always_true();
    int extras_done = save_is_weapon_select_unlocked() && save_is_metal_mode_unlocked();
    int missions_done = gallery_all_cards_owned() && mission_all_unlocked();
    int all_cleared = mission_all_cleared();
    int background;

    if (characters_done && stages_done && theater_done && gallery_done && extras_done &&
        missions_done) {
        if (all_cleared)
            background = 3;
        else
            background = 2;
    } else if (characters_done) {
        background = 1;
    } else {
        background = 0;
    }
    scroll_load_numbered_picture(g_work_ram, background);
}

void menu_prepare_title(void)
{
    menu_load_title_background();
    menu_init_main(1);
}
