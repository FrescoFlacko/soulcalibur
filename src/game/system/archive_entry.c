/* @unit 8c01bde0-8c01bea0 -round=zero -speed */
#include "game/fighter.h"

extern float njFraction(float x);

int archive_get_entry(int *table, int n) {
    int *base = table;
    int *v0;
    int count = *(table++);
    if (n >= count)
        n = count - 1;
    v0 = table + n;
    return ((int) base) + (*v0);
}

int archive_get_entry_size(int *table, int n)
{
    int a = archive_get_entry(table, n);
    int b = archive_get_entry(table, n + 1);

    return b - a;
}

int align_up_4(int n)
{
    return (n + 3) & ~3;
}

int align_up_32(int n)
{
    return (n + 31) & ~31;
}

float math_fixed12_to_float(int v)
{
    return (float)v / 4096.0f;
}

float math_wrap_half_turn(float x)
{
    if (x > 0.0f) {
        x = njFraction(x);
        if (x > 0.5f)
            x += -1.0f;
    } else {
        x = njFraction(x);
        if (x < -0.5f)
            x += 1.0f;
    }
    return x;
}
