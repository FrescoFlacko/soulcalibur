/* @unit 8c02d8a0-8c02d900 -round=zero -speed */
/* Clears a fighter's draw flags and skin overrides. */
#include "game/fighter.h"

extern System g_system;
extern int g_system_skin_override[2];

void fighter_clear_draw_flags(void)
{
    int i = 0;

    do {
        g_system.hits[i] = 0;
        i++;
        g_system.hits[i] = 0;
        i++;
    } while (i < 2);
}

void fighter_clear_skin_overrides(void)
{
    int *p = g_system_skin_override;

    p[0] = p[1] = 0;
}
