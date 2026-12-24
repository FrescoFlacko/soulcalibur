/* @unit 8c013d80-8c013e20 @fill NOP:00 -round=zero -speed */
/* Remembers which characters a side has used lately, so that random picks do not repeat. */
#include "game/battle.h"


#define HISTORY_LENGTH 32
#define HISTORY_MOVED 31

void fighter_push_character_history(Fighter *obj, int character)
{
    register int *p = obj->history;
    register int last = 0;
    register int i;

    if (obj->history[31]) {
        register int *to = p;
        register int *from = p + 1;

        for (i = 0; i < HISTORY_MOVED; i++, to++)
            *to = *from++;
        obj->history[31] = 0;
    }
    for (i = 0; i < HISTORY_LENGTH; i++) {
        if (*p == 0) {
            if (last != character)
                *p = character;
            break;
        }
        last = *p++;
    }
}

int fighter_character_history_has(Fighter *obj, int character)
{
    int i;

    int *p = obj->history;

    for (i = 0; i < HISTORY_LENGTH; i++, p++)
        if (*p == character)
            return 1;
    return 0;
}
