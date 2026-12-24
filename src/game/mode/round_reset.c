/* @unit 8c039d20-8c039ee0 -round=zero -speed */
/* Gets the match ready to load its fighters and stage. */
#include "game/game_state.h"
#include "game/sc_gameplay_defs.h"

typedef struct {
    char pad_0000[4];
    unsigned char slot[7][64];
    int color[7];
} DemoSlots;

extern Fighter g_fighters[2];
extern GameState g_match;
extern System g_system;
extern DemoSlots g_mode_work;
extern int g_match_rule;
extern int g_stage_id;
extern void file_queue_abort(void);
extern void bgm_stop(void);
extern void sound_stop_all(void);
extern void screen_wipe_stop(void);
extern void color_clamp_reset(void);
extern void hud_hide_info_panel(void);
extern void fighter_pick_borrowed_style(Fighter *f);
extern void mode_setup_next_opponent(void);
extern void versus_screen_init(int n);

int fighter_is_inferno_third_costume(Fighter *f)
{
    if (f->character == SC_CHAR_INFERNO && f->costume == 2)
        return 1;
    return 0;
}

#define READ_ITEMS 7

void mode_dataread_start(void)
{
    unsigned int i;
    System *sys;
    GameState *game = &g_match;
    DemoSlots *work = &g_mode_work;
    file_queue_abort();
    bgm_stop();
    switch ((sys = &g_system)->previous_main_mode) {
    case SC_MODE_MISSION:
    case SC_MODE_CHARACTER_SELECT:
        break;
    default:
        sound_stop_all();
        break;
    }
    screen_wipe_stop();
    color_clamp_reset();
    hud_hide_info_panel();
    g_fighters[0].round_wins = (g_fighters[1].round_wins = 0);
    if (g_fighters[0].locked_style == 0)
        fighter_pick_borrowed_style(&g_fighters[0]);
    if (g_fighters[1].locked_style == 0)
        fighter_pick_borrowed_style(&g_fighters[1]);
    if (g_match_rule == SC_RULE_ARCADE) {
        if (g_fighters[0].control_type == SC_CONTROL_CPU)
            sys->skin_override[0] = 0;
        if (g_fighters[1].control_type == SC_CONTROL_CPU)
            sys->skin_override[1] = 0;
    }
    mode_setup_next_opponent();
    if ((!fighter_is_inferno_third_costume(&g_fighters[0])) &&
        (!fighter_is_inferno_third_costume(&g_fighters[1])))
        ;
    else
        g_stage_id = SC_STAGE_CHAOS;
    for (i = 0; i < READ_ITEMS; i++) {
        g_mode_work.slot[i][0] = 0;
        g_mode_work.color[i] = SC_COLOR_YELLOW;
    }
    versus_screen_init(1);
}
