/* @unit 8c01c3a0-8c01c440 @fill NOP:00 -round=zero -speed */
#include "game/combat.h"

void math_polar_to_vector(float *out, float r, float a, float b) {
    float v1;
    float v0;
    float s1;
    float c1;
    float s2;
    fsca((int) (65536.0f * a), &s1, &c1);
    fsca((int) (b * 65536.0f), &s2, &v0);
    out[0] = (r * s1) * v0;
    out[1] = -(r * s2);
    v1 = r * v0;
    out[2] = v1 * c1;
}

int input_mirror_left_right(int v)
{
    int r = v & ~0xC00;

    if (v & 0x800)
        r |= 0x400;
    if (v & 0x400)
        r |= 0x800;
    return r;
}
