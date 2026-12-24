/* @unit 8c01e340-8c01e440 -round=zero -speed */
/* Starts or clears the subtitle of a win quote. */
#include "game/battle.h"
#include "game/sc_ui_defs.h"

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

void subtitle_start_win_quote(Fighter *fighter, int quote)
{
    int character = fighter->character.i_5C30;
    int k = fighter->style - 1;

    if (quote == 0) {
        subtitle_clear();
        return;
    }
    if (g_system_play_kind != SC_PLAY_IN_GAME)
        return;
    if (g_win_quote_enabled == 0)
        return;
    switch (g_match.scene) {
    case SC_SCENE_INTRO_BOTH:
    case SC_SCENE_INTRO_NEW_FIGHTER:
    case SC_SCENE_GAME_OVER:
    case SC_SCENE_CONTINUE:
    case SC_SCENE_NAME_ENTRY:
        return;
    }
    switch (character) {
    case SC_CHAR_INFERNO:
    case SC_CHAR_VOLDO:
    case SC_CHAR_LIZARDMAN:
        return;
    case SC_CHAR_EDGE_MASTER:
        g_match.subtitle_text = g_win_quote_table_edge_master[k][quote - 1];
        break;
    default:
        g_match.subtitle_text = g_win_quote_table[k][quote - 1];
        break;
    }
    if (g_match.subtitle_text == 0)
        return;
    g_match.subtitle_state = 1;
    g_match.subtitle_time = 0;
}
