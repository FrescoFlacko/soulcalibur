/* @unit 8c0c3ae0-8c0c3b80 @fill NOP:00 -round=zero -speed */
#include "machine.h"

typedef struct {
    float x, y, z, w;
} Vec4;

extern float k_float_max;

int render_project_to_screen(Vec4 *src, Vec4 *dst)
{
    float z;
    int ret;

    ftrv((float *)src, (float *)dst);
    z = dst->z;
    if (z > 0.0f) {
        z = 1.0f / z;
        dst->x = dst->x * z + 320.0f;
        dst->y = dst->y * z + 240.0f;
        dst->z = z;
        dst->w = 1.0f;
        ret = 0;
    } else {
        dst->x *= k_float_max;
        dst->y *= k_float_max;
        dst->z = dst->w = k_float_max;
        ret = 1;
    }
    return ret;
}
