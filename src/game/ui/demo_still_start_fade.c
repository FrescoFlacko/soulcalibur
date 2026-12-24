/* @unit 8c036ac0-8c036b40 -round=zero -speed */
/* Fade from white for a still of the attract mode; also runs the save after a new unlock. */
#include "game/fighter.h"
#include "game/sc_ui_defs.h"

extern System g_system;
extern int g_mode_work;
extern int unlock_notice_update(void);
extern void mode_autosave_update(void);
extern void fade_start();

void save_release_run(void)
{
    System *sys = &g_system;
    int running = 1;

    if (g_mode_work != -1) {
        if (sys->save_reason == 12)
            running = unlock_notice_update();
    }
    if (running == 0)
        sys->unk_0210++;
    else
        sys->unk_0210 = 0;
    mode_autosave_update();
}

void demo_still_start_fade(void)
{
    fade_start(SC_FADE_FROM_WHITE, 40);
}
