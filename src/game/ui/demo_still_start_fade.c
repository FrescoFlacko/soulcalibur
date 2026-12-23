/* @unit 8c036ac0-8c036b40 -round=zero -speed */
#include "game/fighter.h"

extern System g_system;
extern int g_mode_work;
extern int unlock_notice_update(void);
extern void mode_autosave_update(void);
extern void fade_start();

void save_release_run(void)
{
    System *sys = &g_system;
    int n = 1;

    if (g_mode_work != -1) {
        if (sys->save_reason == 12)
            n = unlock_notice_update();
    }
    if (n == 0)
        sys->unk_0210++;
    else
        sys->unk_0210 = 0;
    mode_autosave_update();
}

void demo_still_start_fade(void)
{
    fade_start(7, 40);
}
