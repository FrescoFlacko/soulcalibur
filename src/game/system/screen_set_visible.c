/* @unit 8c01cc60-8c01cd20 -round=zero -speed */
/* Shows or hides the screen, stops all sound, and counts the active fighters. */
#include "game/fighter.h"
#include "game/sc_ui_defs.h"

extern Fighter g_fighters[2];
extern System g_system;
extern void bgm_stop(void);
extern void sound_stop_effects(void);
extern void midi_stop_songs(void);
extern void sound_stop_all(void);
extern void kmSetPixelClipping(int x0, int y0, int x1, int y1);

void screen_set_visible(int on)
{
    if (on)
        kmSetPixelClipping(0, 0, SC_SCREEN_WIDTH, SC_SCREEN_HEIGHT);
    else
        kmSetPixelClipping(0, 0, 0, 0);
}

void sound_stop_everything(void)
{
    bgm_stop();
    sound_stop_effects();
    midi_stop_songs();
    sound_stop_all();
}

void fighter_count_active(void)
{
    Fighter *fighter;
    int size = sizeof(Fighter);

    g_system.active_fighters = 0;
    for (fighter = g_fighters; fighter < &g_fighters[2];) {
        if (fighter->active)
            g_system.active_fighters++;
        fighter = (Fighter *)((char *)fighter + size);
    }
}
