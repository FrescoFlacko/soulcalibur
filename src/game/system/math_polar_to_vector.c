/* @unit 8c01c3a0-8c01c440 @fill NOP:00 -round=zero -speed */
/* A vector from a length and two angles; also swaps left and right in pad bits. */
#include "game/combat.h"
#include "game/sc_ui_defs.h"

void math_polar_to_vector(float *out, float length, float yaw, float pitch)
{
    float flat_length;
    float cos_pitch;
    float sin_yaw;
    float cos_yaw;
    float sin_pitch;
    fsca((int)(65536.0f * yaw), &sin_yaw, &cos_yaw);
    fsca((int)(pitch * SC_ANGLE_UNITS), &sin_pitch, &cos_pitch);
    out[0] = (length * sin_yaw) * cos_pitch;
    out[1] = -(length * sin_pitch);
    flat_length = length * cos_pitch;
    out[2] = flat_length * cos_yaw;
}

int input_mirror_left_right(int v)
{
    int mirrored = v & ~0xC00;

    if (v & 0x800)
        mirrored |= 0x400;
    if (v & 0x400)
        mirrored |= 0x800;
    return mirrored;
}
