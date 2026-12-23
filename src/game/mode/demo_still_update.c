/* @unit 8c036b40-8c036ba0 @fill NOP:00 -round=zero -speed */
#include "game/fighter.h"

extern System g_system;
extern float mode_time_get_ramp(int time, int len);
extern void fade_start();
extern void scroll_draw(void);

int demo_still_update(void)
{
    float x = mode_time_get_ramp(300, 40);

    if (g_system.mode_time == 260)
        fade_start(6, 40);
    scroll_draw();
    if (x >= 1.0f)
        return 1;
    return 0;
}
