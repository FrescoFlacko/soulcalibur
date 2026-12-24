/* @unit 8c0c3300-8c0c3340 @fill nop:00 -round=zero -speed */
/* Sets the style of a fighter's weapon trail; style 14 keeps the current one. */
#include "game/raw_access.h"

void trail_set_current_style(char *fighter, int v)
{
    short *style = (short *)(fighter + 23544);
    int kind = v & 15;

    if (kind == 14)
        kind = *style & 15;
    *style = (v & ~15) | kind;
}
