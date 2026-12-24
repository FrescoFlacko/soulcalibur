/* @unit 8c0e1140-8c0e1160 -round=zero -speed */
/* Copies three initials. */
#include "game/raw_access.h"

void text_copy_initials(char *dest, char *source)
{
    int i;

    for (i = 0; i < 3; i++)
        *dest++ = *source++;
    *dest = 0;
}
