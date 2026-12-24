/* @unit 8c0f2e80-8c0f2f80 @fill nop:00 -round=zero -speed */
/* Fills the fog table with an even slope. */
#include "game/raw_access.h"

extern void kmSetFogTable(float *table);
typedef union {
    unsigned long packed;
    unsigned char argb[4];
} PackedColor;

extern void kmSetFogTableColor(PackedColor color);
extern void kmSetFogDensity(int density);

void render_set_linear_fog(int color, float scale)
{
    float table[128];
    PackedColor packed_color;
    int i;

    for (i = 0; i < 128; i++) {
        table[127 - i] = i / 128.0f * scale;
        if (table[127 - i] > 1.0f)
            table[127 - i] = 1.0f;
    }
    kmSetFogTable(table);
    packed_color.packed = color;
    kmSetFogTableColor(packed_color);
    kmSetFogDensity(0xFF10);
}
