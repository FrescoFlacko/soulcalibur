/* @unit 8c04cc28-8c04cd20 -round=zero -speed */
/* The "if (0)" and "if (77) ; else" lines are matching aids: they emit no code. */
#include "game/sh4_math.h"

/* A turn about an axis, from the sine and the cosine of the angle */
void math_mtx_rot_axis_sincos(float *m, float *axis, float s, float c)
{
    float kyz, ky, kxz, sx, k, sy, x, y, z, kxy, sz;
    y = axis[1];
    k = 1.0f - c;
    if (0) *axis = s; /* SHC regalloc barrier */
    z = axis[2];
    x = axis[0];
    kxy = k * x;
    kyz = k * y * z;
    sy = y * s;
    kxz = kxy * z;
    kxy *= y;
    ky = k * y;
    sx = s * x;
    m += 16;
    sz = s * z;
    *m = 1.0f;
m -= 4;
    if (77) ; else *m = k; /* SHC regalloc barrier */
    *--m = 0.0f;
    *--m = k * z * z + c;
    *--m = kyz - sx;
    *--m = sy + kxz;
    *--m = 0.0f;
    *--m = sx + kyz;
    *--m = ky * y + c;
    *--m = kxy - sz;
    *--m = 0.0f;
    *--m = kxz - sy;
    *--m = sz + kxy;
    *--m = k * x * x + c;
}

/* A turn about an axis by an angle in turns */
void math_mtx_rot_axis(float *m, float *axis, float angle)
{
    float s, c;

    fsca((int)(angle * 65536.0f), &s, &c);
    math_mtx_rot_axis_sincos(m, axis, s, c);
}

/* Clears size bytes, a word at a time from the end */
void memory_clear_words(int start, int size)
{
    int p;

    size = size >> 2;
    p = size * 4 + start;
    while (size-- > 0) {
        p -= 4;
        *(int *)p = 0;
    }
}
