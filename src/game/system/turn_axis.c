/* @unit 8c04cc28-8c04cd20 -round=zero -speed */
/* The "if (0)" and "if (77) ; else" lines are matching aids: they emit no code. */
#include "game/sh4_math.h"
#include "game/sc_ui_defs.h"

/* A turn about an axis, from the sine and the cosine of the angle */
void math_mtx_rot_axis_sincos(float *m, float *axis, float sine, float cosine)
{
    float scaled_yz, scaled_y, scaled_xz, sin_x, one_minus_cos, sin_y, x, y, z, scaled_xy, sin_z;
    y = axis[1];
    one_minus_cos = 1.0f - cosine;
    if (0)
        *axis = sine; /* SHC regalloc barrier */
    z = axis[2];
    x = axis[0];
    scaled_xy = one_minus_cos * x;
    scaled_yz = one_minus_cos * y * z;
    sin_y = y * sine;
    scaled_xz = scaled_xy * z;
    scaled_xy *= y;
    scaled_y = one_minus_cos * y;
    sin_x = sine * x;
    m += 16;
    sin_z = sine * z;
    *m = 1.0f;
    m -= 4;
    if (77)
        ;
    else
        *m = one_minus_cos; /* SHC regalloc barrier */
    *--m = 0.0f;
    *--m = one_minus_cos * z * z + cosine;
    *--m = scaled_yz - sin_x;
    *--m = sin_y + scaled_xz;
    *--m = 0.0f;
    *--m = sin_x + scaled_yz;
    *--m = scaled_y * y + cosine;
    *--m = scaled_xy - sin_z;
    *--m = 0.0f;
    *--m = scaled_xz - sin_y;
    *--m = sin_z + scaled_xy;
    *--m = one_minus_cos * x * x + cosine;
}

/* A turn about an axis by an angle in turns */
void math_mtx_rot_axis(float *matrix, float *axis, float angle)
{
    float sine, cosine;

    fsca((int)(angle * SC_ANGLE_UNITS), &sine, &cosine);
    math_mtx_rot_axis_sincos(matrix, axis, sine, cosine);
}

/* Clears size bytes, a word at a time from the end */
void memory_clear_words(int start, int size)
{
    int place;

    size = size >> 2;
    place = size * 4 + start;
    while (size-- > 0) {
        place -= 4;
        *(int *)place = 0;
    }
}
