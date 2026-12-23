/* @unit 8c01e340-8c01e440 -round=zero -speed */
#include "game/battle.h"

extern GameState g_match;
extern int g_win_quote_enabled;
extern int g_system_play_kind;
extern int g_win_quote_table_edge_master[][20];
extern int g_win_quote_table[][20];

void subtitle_clear(void)
{
    g_match.subtitle_state = 0;
    g_match.subtitle_text = 0;
    g_match.subtitle_time = 0;
}

void subtitle_start_win_quote(Fighter *f, int n)
{
    int c = f->character.i_5C30;
    int k = f->style - 1;

    if (n == 0) {
        subtitle_clear();
        return;
    }
    if (g_system_play_kind != 1)
        return;
    if (g_win_quote_enabled == 0)
        return;
    switch (g_match.scene) {
    case 4:
    case 5:
    case 3:
    case 2:
    case 16:
        return;
    }
    switch (c) {
    case 19:
    case 5:
    case 14:
        return;
    case 16:
        g_match.subtitle_text = g_win_quote_table_edge_master[k][n - 1];
        break;
    default:
        g_match.subtitle_text = g_win_quote_table[k][n - 1];
        break;
    }
    if (g_match.subtitle_text == 0)
        return;
    g_match.subtitle_state = 1;
    g_match.subtitle_time = 0;
}
