/* @unit 8c0ef660-8c0ef6c0 @fill nop:00 -round=zero -speed */
#include "game/raw_access.h"

extern void jpeg_open(int a, int b, int *out);
extern void jpeg_decode_image(int a);

void jpeg_decode(int a, int b, int c, int *out)
{
    jpeg_open(a, b, out);
    if (*out == 0)
        jpeg_decode_image(c);
}
