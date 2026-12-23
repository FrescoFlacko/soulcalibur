/* @unit 8c0e1140-8c0e1160 -round=zero -speed */
#include "game/raw_access.h"

void text_copy_initials(char *dst, char *src)
{
    int i;

    for (i = 0; i < 3; i++)
        *dst++ = *src++;
    *dst = 0;
}
