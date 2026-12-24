/* @unit 8c036b40-8c036ba0 @fill NOP:00 -round=zero -speed */
/* Shows the scrolling picture of the demo for five seconds, then fades out. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

extern System g_system;
extern float mode_time_get_ramp(int time, int len);
extern void fade_start();
extern void scroll_draw(void);

#define STILL_FRAMES 300
#define FADE_FRAMES 40
#define FADE_START 260

int demo_still_update(void)
{
    float x = mode_time_get_ramp(STILL_FRAMES, FADE_FRAMES);

    if (g_system.mode_time == FADE_START)
        fade_start(SC_FADE_TO_BLACK, FADE_FRAMES);
    scroll_draw();
    if (x >= 1.0f)
        return 1;
    return 0;
}
