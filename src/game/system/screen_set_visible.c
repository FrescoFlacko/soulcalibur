/* @unit 8c01cc60-8c01cd20 -round=zero -speed */
#include "game/fighter.h"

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
        kmSetPixelClipping(0, 0, 640, 480);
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
    Fighter *p;
    int size = sizeof(Fighter);

    g_system.active_fighters = 0;
    for (p = g_fighters; p < &g_fighters[2];) {
        if (p->active)
            g_system.active_fighters++;
        p = (Fighter *)((char *)p + size);
    }
}
