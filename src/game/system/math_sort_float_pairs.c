/* @unit 8c0cc820-8c0cc960 -round=zero -speed */
/* Sorts (number, key) pairs by a float key; also interpolation helpers. */
#include "game/raw_access.h"

typedef struct {
    int id;
    float key;
} SortItem;


float math_sort_float_pairs(SortItem *items, int count, int desc)
{
    SortItem hold;
    SortItem *low, *high;
    SortItem *mark;
    SortItem *spare;
    int i, swap;

    if (count < 2)
        return 1.0f;
    for (mark = items, i = 0, spare = &hold; i < count - 1; i++, mark++) {
        low = mark;
        high = mark + 1;
        do {
            if (desc == 0)
                swap = low->key < high->key;
            else
                swap = low->key > high->key;
            if (!swap)
                break;
            spare->key = low->key;
            spare->id = low->id;
            low->key = high->key;
            low->id = high->id;
            high->key = spare->key;
            high->id = spare->id;
            low--;
            high--;
        } while (high != items);
    }
}

float math_scale_by_min_one(float value, float divisor)
{
    if (divisor < 1.0f)
        divisor = 1.0f;
    divisor = 1.0f / divisor;
    value = value / divisor;
    return value;
}

float math_fraction(float x)
{
    int i = (int)x;
    float rest = x - i;

    return rest;
}

float math_lerp_turn(float x, float y, float amount)
{
    float from;
    register float to;
    float difference;

    from = math_fraction(math_fraction(x + 1.0f) + 1.0f);
    to = math_fraction(math_fraction(y + 1.0f) + 1.0f);
    difference = to - from;
    if (fabs(difference) < 0.5f)
        return from + difference * amount;
    else
        return from + (1.0f - difference) * amount;
}

float math_lerp_float(float x, float y, float amount)
{
    return x + (y - x) * amount;
}
