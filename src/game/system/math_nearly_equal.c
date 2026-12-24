/* @unit 8c0cc960-8c0cca20 -round=zero -speed */
/* Comparisons with a tolerance, and a product kept between a least and a greatest size. */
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

float math_scale_clamp_step(float x, float y, float upper, float lower)
{
    x *= y;
    if (x < 0.0f) {
        y = -upper;
        x = y > x ? y : x;
        y = -lower;
        x = x > y ? y : x;
    } else {
        x = x > upper ? upper : x;
        x = lower > x ? lower : x;
    }
    return x;
}