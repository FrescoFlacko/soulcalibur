/* @unit 8c0c3ae0-8c0c3b80 @fill NOP:00 -round=zero -speed */
/* Projects a point with the loaded matrix; returns 1 if it lies behind the camera. */
#include "machine.h"
#include "game/sc_ui_defs.h"

typedef struct {
    float x, y, z, w;
} Vec4;

extern float k_float_max;

int render_project_to_screen(Vec4 *source, Vec4 *dest)
{
    float z;
    int result;

    ftrv((float *)source, (float *)dest);
    z = dest->z;
    if (z > 0.0f) {
        z = 1.0f / z;
        dest->x = dest->x * z + SC_SCREEN_CENTER_X;
        dest->y = dest->y * z + SC_SCREEN_CENTER_Y;
        dest->z = z;
        dest->w = 1.0f;
        result = 0;
    } else {
        dest->x *= k_float_max;
        dest->y *= k_float_max;
        dest->z = dest->w = k_float_max;
        result = 1;
    }
    return result;
}
