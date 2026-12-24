/* @unit 8c033860-8c0338e0 -round=zero -speed */
/* Mode OPENINGWATCH: the opening seen from the theater. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

extern GameState g_match;
extern Fighter g_fighters[2];

extern int g_mode_work[2];
extern int opening_update(void);
extern void mode_change();

void mode_openingwatch_update(void)
{
    int next_mode;
    int result;
    if (result = opening_update()) {
        g_fighters[0].control_type = g_mode_work[0];
        g_fighters[1].control_type = g_mode_work[1];
        g_fighters[0].rounds_since_entry++;
        next_mode = (g_match.unk_0194 && (result == 1)) ? (SC_MODE_OPENING_THEATER_INIT)
                                                        : (SC_MODE_CHARACTER_SELECT_INIT);
        mode_change(next_mode);
    }
}
