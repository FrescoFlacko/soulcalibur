/* @unit 8c057540-8c0575c0 -round=zero -speed */
/* Mission mode: the menu items for the map, the gallery and the character select. */
#include "game/sc_ui_defs.h"

extern int g_mode_work;
extern void menu_window_close(void);
extern void sound_play_se(int, int, int, int);

void mission_menu_select_move(void)
{
    menu_window_close();
    g_mode_work = 2;
    if (0) /* SHC regalloc barrier */
        sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, SC_SE_VOICE_DECIDE_1P);
}

void mission_menu_select_gallery(void)
{
    menu_window_close();
    g_mode_work = 3;
    sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, SC_SE_VOICE_DECIDE_1P);
}

void mission_menu_select_character(void)
{
    menu_window_close();
    g_mode_work = 4;
    sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, SC_SE_VOICE_DECIDE_1P);
}
