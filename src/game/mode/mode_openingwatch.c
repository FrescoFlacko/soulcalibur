/* @unit 8c033860-8c0338e0 -round=zero -speed */
#include "game/fighter.h"

extern GameState g_match;
extern Fighter g_fighters[2];

extern int g_mode_work[2];
extern int opening_update(void);
extern void mode_change();

void mode_openingwatch_update(void)
{
    int v0;
    int r;
    if (r = opening_update()) {
        g_fighters[0].control_type = g_mode_work[0];
        g_fighters[1].control_type = g_mode_work[1];
        g_fighters[0].rounds_since_entry++;
        v0 = (g_match.unk_0194 && (r == 1)) ? (46) : (14);
        mode_change(v0);
    }
}
