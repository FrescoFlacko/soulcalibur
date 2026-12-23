/* @unit 8c0c08a0-8c0c0a60 @fill nop:00 -round=zero -speed */
/* Matrix scale and XMTRX vertex projection to the 640x480 screen. */
#include "game/raw_access.h"

extern float k_float_max;

void math_matrix_scale_axes(Mtx *m, Vec3 *s)
{
    float k;

    k = s->x;
    m->m00 *= k;
    m->m01 *= k;
    m->m02 *= k;
    k = s->y;
    m->m10 *= k;
    m->m11 *= k;
    m->m12 *= k;
    k = s->z;
    m->m20 *= k;
    m->m21 *= k;
    m->m22 *= k;
}

int math_project_point(Vec4 *src, Vec4 *dst)
{
    int clip;
    float w;

    ftrv((float *)src, (float *)dst);
    w = dst->z;
    if (!(w > 0.0f)) {
        w = k_float_max;
        clip = 1;
    } else {
        clip = 0;
        w = 1.0f / w;
    }
    dst->x = dst->x * w + 320.0f;
    dst->y = dst->y * w + 240.0f;
    dst->w = w;
    return clip;
}

int math_project_points(Vec4 *src, Vec4 *dst, int n)
{
    int clip = 0;
    float w;

    while (n > 0) {
        ftrv((float *)src, (float *)dst);
        w = dst->z;
        if (!(w > 0.0f)) {
            w = k_float_max;
            clip = 1;
        } else {
            w = 1.0f / w;
        }
        dst->x = dst->x * w + 320.0f;
        dst->y = dst->y * w + 240.0f;
        dst->w = w;
        src++;
        dst++;
        n--;
    }
    return clip;
}

int math_project_points_reversed(Vec4 *src, Vec4 *dst, int n)
{
    int clip = 0;
    float w;

    src += n - 1;
    while (n > 0) {
        ftrv((float *)src, (float *)dst);
        w = dst->z;
        if (!(w > 0.0f)) {
            w = k_float_max;
            clip = 1;
        } else {
            w = 1.0f / w;
        }
        dst->x = dst->x * w + 320.0f;
        dst->y = dst->y * w + 240.0f;
        dst->w = w;
        src--;
        dst++;
        n--;
    }
    return clip;
}
