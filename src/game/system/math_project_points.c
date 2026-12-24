/* @unit 8c0c08a0-8c0c0a60 @fill nop:00 -round=zero -speed */
/* Matrix scale and XMTRX vertex projection to the 640x480 screen. */
#include "game/raw_access.h"
#include "game/sc_ui_defs.h"

extern float k_float_max;

void math_matrix_scale_axes(Mtx *matrix, Vec3 *scale)
{
    float k;

    k = scale->x;
    matrix->m00 *= k;
    matrix->m01 *= k;
    matrix->m02 *= k;
    k = scale->y;
    matrix->m10 *= k;
    matrix->m11 *= k;
    matrix->m12 *= k;
    k = scale->z;
    matrix->m20 *= k;
    matrix->m21 *= k;
    matrix->m22 *= k;
}

int math_project_point(Vec4 *source, Vec4 *dest)
{
    int clip;
    float w;

    ftrv((float *)source, (float *)dest);
    w = dest->z;
    if (!(w > 0.0f)) {
        w = k_float_max;
        clip = 1;
    } else {
        clip = 0;
        w = 1.0f / w;
    }
    dest->x = dest->x * w + SC_SCREEN_CENTER_X;
    dest->y = dest->y * w + SC_SCREEN_CENTER_Y;
    dest->w = w;
    return clip;
}

int math_project_points(Vec4 *source, Vec4 *dest, int count)
{
    int clip = 0;
    float w;

    while (count > 0) {
        ftrv((float *)source, (float *)dest);
        w = dest->z;
        if (!(w > 0.0f)) {
            w = k_float_max;
            clip = 1;
        } else {
            w = 1.0f / w;
        }
        dest->x = dest->x * w + SC_SCREEN_CENTER_X;
        dest->y = dest->y * w + SC_SCREEN_CENTER_Y;
        dest->w = w;
        source++;
        dest++;
        count--;
    }
    return clip;
}

int math_project_points_reversed(Vec4 *source, Vec4 *dest, int count)
{
    int clip = 0;
    float w;

    source += count - 1;
    while (count > 0) {
        ftrv((float *)source, (float *)dest);
        w = dest->z;
        if (!(w > 0.0f)) {
            w = k_float_max;
            clip = 1;
        } else {
            w = 1.0f / w;
        }
        dest->x = dest->x * w + SC_SCREEN_CENTER_X;
        dest->y = dest->y * w + SC_SCREEN_CENTER_Y;
        dest->w = w;
        source--;
        dest++;
        count--;
    }
    return clip;
}
