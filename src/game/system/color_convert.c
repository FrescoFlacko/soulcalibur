/* @unit 8c01bea0-8c01c240 -round=zero -speed */
#include "game/battle.h"


extern ColorWork g_scratch_work;

void color_hsv_to_rgb(int h, int s, int v) {
    register int f;
    register int p;
    register int q;
    register int t;
    ColorWork *w;
    h *= 8;
    h %= 1536;
    if (s <= 0)
        s = 0;
    if (255 <= s)
        s = 255;
    f = h % 256;
    p = (((0xFF00 - (s * 256)) * v) + 0x7F80) / 0xFF00;
    q = (((0xFF00 - (s * f)) * v) + 0x7F80) / 0xFF00;
    t = (((0xFF00 - (s * (256 - f))) * v) + 0x7F80) / 0xFF00;
    w = &g_scratch_work;
    switch (h / 256) {
        case 0:
            w->red = v;
            w->green = t;
            w->blue = p;
            break;
        case 1:
            w->red = q;
            w->green = v;
            w->blue = p;
            break;
        case 2:
            w->red = p;
            w->green = v;
            w->blue = t;
            break;
        case 3:
            w->red = p;
            w->green = q;
            w->blue = v;
            break;
        case 4:
            w->red = t;
            w->green = p;
            w->blue = v;
            break;
        case 5:
            w->red = v;
            w->green = p;
            w->blue = q;
            break;
    }
}




void color_hsv_to_rgb_float(int h, int s, float v)
{
    register int f;
    register ColorWork *w;
    register float p;
    register float t;
    register float q;
    float half;

    h *= 8;
    h %= 1536;
    if (s <= 0)
        s = 0;
    if (255 <= s)
        s = 255;
    f = h % 256;
    p = ((float)(0xff00 - s * 256) * v + 32640.0f) / 65280.0f;
    q = ((float)(0xff00 - s * f) * v + 32640.0f) / 65280.0f;
    half = 32640.0f;
    t = ((float)(0xff00 - (256 - f) * s) * v + half) / 65280.0f;
    w = &g_scratch_work;
    switch (h / 256) {
    case 0:
        w->red_float = v;
        w->green_float = t;
        w->blue_float = p;
        return;
    case 1:
        w->red_float = q;
        w->green_float = v;
        w->blue_float = p;
        return;
    case 2:
        w->red_float = p;
        w->green_float = v;
        w->blue_float = t;
        return;
    case 3:
        w->red_float = p;
        w->green_float = q;
        w->blue_float = v;
        return;
    case 4:
        w->red_float = t;
        w->green_float = p;
        w->blue_float = v;
        return;
    case 5:
        w->red_float = v;
        w->green_float = p;
        w->blue_float = q;
        break;
    }
}

void color_rgb_to_hsv(int r, register int g, int b)
{
    register unsigned int which = 0;
    int min;
    int max = b;
    int d, h;
    register int s;
    int cr, cb;
    ColorWork *w;

    if (r > max) {
        max = r;
        which = 1;
    }
    if (g > max) {
        max = g;
        which = 2;
    }
    min = b;
    if (r < min)
        min = r;
    if (g < min)
        min = g;
    d = max - min;
    if (max == 0)
        s = 0;
    else
        s = d * 255 / max;
    if (s == 0)
        h = -1;
    else {
        cb = max - b;
        cr = max - r;
        g = max - g;
        switch (which) {
        case 0:
            h = (g - cr) * 256 / d + 0x400;
            break;
        case 1:
            h = (cb - g) * 256 / d;
            break;
        case 2:
            h = (cr - cb) * 256 / d + 0x200;
            break;
        }
        if (h < 0)
            h += 0x600;
    }
    w = &g_scratch_work;
    w->hue = h / 8;
    w->sat = s;
    w->value = max;
}

void game_time_set(GameTime *t, int min, int sec, int frac)
{
    t->ticks = (((min * 60 + sec) * 100 + frac) << 12) + 0x1000;
    t->min = min;
    t->sec = sec;
    t->frac = frac;
    t->overflow = 0;
}
