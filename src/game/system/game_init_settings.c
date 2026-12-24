/* @unit 8c03a800-8c03a900 -round=zero -speed */
/* Sets up the saved settings at power-on, and starts the notice screen. */
#include "game/fighter.h"
#include "game/sc_ui_defs.h"

extern System g_system;
extern GameState g_match;
extern char g_stage_debug_name[];
extern int syCfgGetIndividualID(unsigned char *id);
extern void strcpy();
extern void mode_set_return_mode(int n);
extern void mode_change(int n);

void game_init_settings(void)
{
    float one;
    int on = 1;
    System *sys = &g_system;
    GameState *game = &g_match;
    sys->unk_00F8 = 0;
    sys->disc_only = 0;
    sys->stage_light_on = on;
    sys->stage_on = on;
    sys->replay_on = on;
    sys->unk_034C = 0;
    game->solo_damage_scale = 1.0f;
    one = 1.0f;
    game->versus_damage_scale = one;
    sys->unk_02C4 = 17.4545441f;
    sys->unk_02C8 = 420.0f;
    syCfgGetIndividualID(sys->machine_id);
    if (sys->machine_id[0] == 255 && sys->machine_id[1] == 255 && sys->machine_id[2] == 255) {
        sys->unk_0108 = 0;
        sys->disc_only = 0;
    } else {
        sys->unk_0108 = on;
        sys->disc_only = on;
    }
    game->forced_counter_type = -1;
}

void mode_show_notice(int return_mode, char *text)
{
    strcpy(g_stage_debug_name, text);
    mode_set_return_mode(return_mode);
    mode_change(SC_MODE_NOTICE_INIT);
}
