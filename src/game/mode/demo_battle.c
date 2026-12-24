/* @unit 8c036ba0-8c036c20 -round=zero -speed */
/* Starts and runs the attract fight. */
#include "game/fighter.h"

extern System g_system;
extern int g_battle_mode_work;
extern void battle_start(void);
extern void input_set_soft_reset_enabled();
extern void battle_update(void);
extern void hud_hide_info_panel(void);

void demo_battle_start(void)
{
    g_battle_mode_work = 0;
    battle_start();
    input_set_soft_reset_enabled(-1);
}

int demo_battle_run(void)
{
    battle_update();
    hud_hide_info_panel();
    if (g_battle_mode_work) {
        if (!g_system.unk_0108)
            input_set_soft_reset_enabled(1);
        return 1;
    }
    return 0;
}
