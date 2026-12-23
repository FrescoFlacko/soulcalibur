/* @unit 8c039d20-8c039ee0 -round=zero -speed */
#include "game/game_state.h"

typedef struct { char pad_0000[4]; unsigned char slot[7][64]; int color[7]; } DemoSlots;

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
    if (f->character == 19 && f->costume == 2)
        return 1;
    return 0;
}

void mode_dataread_start(void) {
    unsigned int i;
    System *sys;
    GameState *gs = &g_match;
    DemoSlots *work = &g_mode_work;
    file_queue_abort();
    bgm_stop();
    switch ((sys = &g_system)->previous_main_mode) {
        case 63:
        case 15:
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
    if (g_match_rule == 1) {
        if (g_fighters[0].control_type == 1)
            sys->skin_override[0] = 0;
        if (g_fighters[1].control_type == 1)
            sys->skin_override[1] = 0;
    }
    mode_setup_next_opponent();
    if ((!fighter_is_inferno_third_costume(&g_fighters[0])) && (!fighter_is_inferno_third_costume(&g_fighters[1])))
        ;
    else
        g_stage_id = 14;
    for (i = 0; i < 7; i++) {
        g_mode_work.slot[i][0] = 0;
        g_mode_work.color[i] = 0xffe8e800;
    }
    versus_screen_init(1);
}
