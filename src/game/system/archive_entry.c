/* @unit 8c01bde0-8c01bea0 -round=zero -speed */
/* Entries of an offset table in memory, rounding up to 4 or 32, and two number helpers. */
#include "game/fighter.h"
#include "game/sc_ui_defs.h"

extern float njFraction(float x);

int archive_get_entry(int *table, int index)
{
    int *base = table;
    int *entry;
    int count = *(table++);
    if (index >= count)
        index = count - 1;
    entry = table + index;
    return ((int)base) + (*entry);
}

int archive_get_entry_size(int *table, int index)
{
    int start = archive_get_entry(table, index);
    int end = archive_get_entry(table, index + 1);

    return end - start;
}

int align_up_4(int size)
{
    return (size + 3) & ~3;
}

int align_up_32(int size)
{
    return (size + SC_ALIGN_32) & ~SC_ALIGN_32;
}

float math_fixed12_to_float(int v)
{
    return (float)v / SC_FIXED_ONE;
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
