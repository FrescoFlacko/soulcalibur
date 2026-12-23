/* @unit 8c0cccc0-8c0ccd80 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    int raw;
    short min;
    short sec;
    short cs;
    short unk_0A;
} SplitTime;

float math_scaled_turn_delta(float a, float b, float c)
{
    int n;
    float d, e;

    a = fabs(a);
    b = fabs(b);
    n = (int)(b - a);
    if ((float)n >= 0.5f) {
        n -= 1.0f;
    } else if ((float)n <= -0.5f) {
        n += 1.0f;
    }
    return (float)n * c;
}

void math_split_time(SplitTime *t, int val)
{
    struct { int v; } cs;
    int p;
    int sec;
    int a;
    int b;

    p = val / 4096;
    t->min = p / 6000;
    cs.v = p = p - p / 6000 * 6000;
    sec = p / 100;
    t->sec = sec;
    a = cs.v;
    b = a - sec * 100;
    t->cs = b;
    t->raw = val;
    t->unk_0A = 0;
}
