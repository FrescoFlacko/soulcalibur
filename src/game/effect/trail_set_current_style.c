/* @unit 8c0c3300-8c0c3340 @fill nop:00 -round=zero -speed */
#include "game/raw_access.h"

void trail_set_current_style(char *p, int v)
{
    short *q = (short *)(p + 23544);
    int lo = v & 15;

    if (lo == 14)
        lo = *q & 15;
    *q = (v & ~15) | lo;
}
