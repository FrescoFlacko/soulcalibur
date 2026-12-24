/* @unit 8c0cccc0-8c0ccd80 -round=zero -speed */
/* Difference of two angles, and a time split into minutes, seconds and hundredths. */
#include "game/raw_access.h"

typedef struct {
    int raw;
    short min;
    short sec;
    short cs;
    short unk_0A;
} SplitTime;

float math_scaled_turn_delta(float from, float to, float scale)
{
    int whole;
    float unused1, unused2;

    from = fabs(from);
    to = fabs(to);
    whole = (int)(to - from);
    if ((float)whole >= 0.5f) {
        whole -= 1.0f;
    } else if ((float)whole <= -0.5f) {
        whole += 1.0f;
    }
    return (float)whole * scale;
}

void math_split_time(SplitTime *split_time, int ticks)
{
    struct {
        int v;
    } left;
    int hundredths;
    int sec;
    int rest;
    int part;

    hundredths = ticks / 4096;
    split_time->min = hundredths / 6000;
    left.v = hundredths = hundredths - hundredths / 6000 * 6000;
    sec = hundredths / 100;
    split_time->sec = sec;
    rest = left.v;
    part = rest - sec * 100;
    split_time->cs = part;
    split_time->raw = ticks;
    split_time->unk_0A = 0;
}
