/* @unit 8c032cc0-8c032d60 @fill NOP:00 -round=zero -speed */
/* Character profile: the menu of voices. */
#include "game/combat.h"

extern Select g_battle_mode_work;
typedef struct {
    int unk_0;
    char *height;
    char *text;
    int unk_C;
    int active;
    int unk_14;
} MenuRow;
extern int g_profile_voice_menu_window[];
typedef struct {
    int a;
    int b;
} Pair;
extern Pair g_profile_voice_page_window;
extern MenuRow g_profile_voice_page_rows[];
extern char k_str_profile_empty_row[], g_profile_voice_first_row_height, g_profile_voice_row_height;
extern int g_match_pads[];
extern RowTable *menu_window_open(int *a, int b, int c, int d);

void profile_open_menu(void)
{
    g_battle_mode_work.rows = menu_window_open(g_profile_voice_menu_window, 0, -2, g_match_pads[0]);
}

void profile_build_menu_rows(int count)
{
    MenuRow *menu_row = g_profile_voice_page_rows;
    Pair *pair;
    int i;

    pair = &g_profile_voice_page_window;
    pair->b = -1;
    for (i = 0; i < count - 1; i++, menu_row++) {
        menu_row->unk_0 = 0;
        if (i == 0)
            menu_row->height = &g_profile_voice_first_row_height;
        else
            menu_row->height = &g_profile_voice_row_height;
        menu_row->text = k_str_profile_empty_row;
        menu_row->unk_C = 0;
        menu_row->active = 1;
        menu_row->unk_14 = 0;
    }
    menu_row->unk_0 = 0;
}
