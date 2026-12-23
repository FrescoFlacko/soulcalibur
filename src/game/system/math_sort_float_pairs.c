/* @unit 8c0cc820-8c0cc960 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    int id;
    float key;
} SortItem;



float math_sort_float_pairs(SortItem *a, int n, int desc)
{
    SortItem tmp;
    SortItem *p, *q;
    SortItem *r;
    SortItem *t;
    int i, k;

    if (n < 2)
        return 1.0f;
    for (r = a, i = 0, t = &tmp; i < n - 1; i++, r++) {
        p = r;
        q = r + 1;
        do {
            if (desc == 0)
                k = p->key < q->key;
            else
                k = p->key > q->key;
            if (!k)
                break;
            t->key = p->key;
            t->id = p->id;
            p->key = q->key;
            p->id = q->id;
            q->key = t->key;
            q->id = t->id;
            p--;
            q--;
        } while (q != a);
    }
}

float math_scale_by_min_one(float a, float b)
{
    if (b < 1.0f)
        b = 1.0f;
    b = 1.0f / b;
    a = a / b;
    return a;
}

float math_fraction(float x)
{
    int i = (int)x;
    float r = x - i;

    return r;
}

float math_lerp_turn(float x, float y, float t)
{
    float a;
    register float b;
    float d;

    a = math_fraction(math_fraction(x + 1.0f) + 1.0f);
    b = math_fraction(math_fraction(y + 1.0f) + 1.0f);
    d = b - a;
    if (fabs(d) < 0.5f)
        return a + d * t;
    else
        return a + (1.0f - d) * t;
}

float math_lerp_float(float x, float y, float t)
{
    return x + (y - x) * t;
}
