/* @unit 8c013d80-8c013e20 @fill NOP:00 -round=zero -speed */
#include "game/battle.h"


void fighter_push_character_history(Fighter *obj, int v)
{
    register int *p = obj->history;
    register int last = 0;
    register int i;

    if (obj->history[31]) {
        register int *d = p;
        register int *s = p + 1;

        for (i = 0; i < 31; i++, d++)
            *d = *s++;
        obj->history[31] = 0;
    }
    for (i = 0; i < 32; i++) {
        if (*p == 0) {
            if (last != v)
                *p = v;
            break;
        }
        last = *p++;
    }
}

int fighter_character_history_has(Fighter *obj, int v)
{
    int i;

    int *p = obj->history;

    for (i = 0; i < 32; i++, p++)
        if (*p == v)
            return 1;
    return 0;
}
