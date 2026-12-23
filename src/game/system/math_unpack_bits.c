/* @unit 8c0ccd80-8c0ccde0 @fill nop:00 -round=zero -speed */
#include "game/raw_access.h"

void math_unpack_bits(int bits, char *p)
{
    *p++ = bits & 1;
    *p++ = bits & 2;
    *p++ = bits & 4;
    *p++ = bits & 8;
    *p++ = bits & 16;
    *p++ = bits & 32;
    *p++ = bits & 64;
    *p++ = bits & 128;
    *p++ = 0;
    *p++ = 0;
    *p++ = 0;
    *p++ = 0;
    *p++ = 0;
    *p++ = 0;
    *p++ = 0;
}
