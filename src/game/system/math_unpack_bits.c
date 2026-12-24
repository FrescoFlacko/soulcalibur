/* @unit 8c0ccd80-8c0ccde0 @fill nop:00 -round=zero -speed */
/* Spreads eight flag bits over bytes. */
#include "game/raw_access.h"

void math_unpack_bits(int bits, char *out)
{
    *out++ = bits & 1;
    *out++ = bits & 2;
    *out++ = bits & 4;
    *out++ = bits & 8;
    *out++ = bits & 16;
    *out++ = bits & 32;
    *out++ = bits & 64;
    *out++ = bits & 128;
    *out++ = 0;
    *out++ = 0;
    *out++ = 0;
    *out++ = 0;
    *out++ = 0;
    *out++ = 0;
    *out++ = 0;
}
