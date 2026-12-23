/* @unit 8c0cc960-8c0cca20 -round=zero -speed */
#include "game/raw_access.h"

int math_nearly_equal(float x, float y)
{
    if (x < y + 0.0001f && x > y - 0.0001f)
        return 1;
    return 0;
}

int math_within_half(float x, float y)
{
    if (x < y + 0.5f && x > y - 0.5f)
        return 1;
    return 0;
}

float math_scale_clamp_step(float x, float y, float lo, float hi)
{
    x *= y;
    if (x < 0.0f) {
        y = -lo;
        x = y > x ? y : x;
        y = -hi;
        x = x > y ? y : x;
    } else {
        x = x > lo ? lo : x;
        x = hi > x ? hi : x;
    }
    return x;
}