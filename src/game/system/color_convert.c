/* @unit 8c01bea0-8c01c240 -round=zero -speed */
/* HSV to RGB and back (hue 0 to 191), and setting a game time. */
#include "game/battle.h"
#include "game/sc_ui_defs.h"

#define LARGEST_BLUE 0 /* the largest part decides the sixth of the colour circle */
#define LARGEST_RED 1
#define LARGEST_GREEN 2


extern ColorWork g_scratch_work;

void color_hsv_to_rgb(int hue, int sat, int value)
{
    register int part;
    register int low;
    register int falling;
    register int rising;
    ColorWork *w;
    hue *= 8;
    hue %= 1536;
    if (sat <= 0)
        sat = 0;
    if (255 <= sat)
        sat = SC_COLOR_MAX;
    part = hue % 256;
    low = (((0xFF00 - (sat * 256)) * value) + 0x7F80) / 0xFF00;
    falling = (((0xFF00 - (sat * part)) * value) + 0x7F80) / 0xFF00;
    rising = (((0xFF00 - (sat * (256 - part))) * value) + 0x7F80) / 0xFF00;
    w = &g_scratch_work;
    switch (hue / 256) {
    case 0:
        w->red = value;
        w->green = rising;
        w->blue = low;
        break;
    case 1:
        w->red = falling;
        w->green = value;
        w->blue = low;
        break;
    case 2:
        w->red = low;
        w->green = value;
        w->blue = rising;
        break;
    case 3:
        w->red = low;
        w->green = falling;
        w->blue = value;
        break;
    case 4:
        w->red = rising;
        w->green = low;
        w->blue = value;
        break;
    case 5:
        w->red = value;
        w->green = low;
        w->blue = falling;
        break;
    }
}


void color_hsv_to_rgb_float(int hue, int sat, float value)
{
    register int part;
    register ColorWork *w;
    register float low;
    register float rising;
    register float falling;
    float half;

    hue *= 8;
    hue %= 1536;
    if (sat <= 0)
        sat = 0;
    if (255 <= sat)
        sat = SC_COLOR_MAX;
    part = hue % 256;
    low = ((float)(0xff00 - sat * 256) * value + 32640.0f) / 65280.0f;
    falling = ((float)(0xff00 - sat * part) * value + 32640.0f) / 65280.0f;
    half = 32640.0f;
    rising = ((float)(0xff00 - (256 - part) * sat) * value + half) / 65280.0f;
    w = &g_scratch_work;
    switch (hue / 256) {
    case 0:
        w->red_float = value;
        w->green_float = rising;
        w->blue_float = low;
        return;
    case 1:
        w->red_float = falling;
        w->green_float = value;
        w->blue_float = low;
        return;
    case 2:
        w->red_float = low;
        w->green_float = value;
        w->blue_float = rising;
        return;
    case 3:
        w->red_float = low;
        w->green_float = falling;
        w->blue_float = value;
        return;
    case 4:
        w->red_float = rising;
        w->green_float = low;
        w->blue_float = value;
        return;
    case 5:
        w->red_float = value;
        w->green_float = low;
        w->blue_float = falling;
        break;
    }
}

void color_rgb_to_hsv(int red, register int green, int blue)
{
    register unsigned int which = LARGEST_BLUE;
    int min;
    int max = blue;
    int range, hue;
    register int sat;
    int red_gap, blue_gap;
    ColorWork *w;

    if (red > max) {
        max = red;
        which = LARGEST_RED;
    }
    if (green > max) {
        max = green;
        which = LARGEST_GREEN;
    }
    min = blue;
    if (red < min)
        min = red;
    if (green < min)
        min = green;
    range = max - min;
    if (max == 0)
        sat = 0;
    else
        sat = range * 255 / max;
    if (sat == 0)
        hue = -1;
    else {
        blue_gap = max - blue;
        red_gap = max - red;
        green = max - green;
        switch (which) {
        case LARGEST_BLUE:
            hue = (green - red_gap) * 256 / range + 0x400;
            break;
        case LARGEST_RED:
            hue = (blue_gap - green) * 256 / range;
            break;
        case LARGEST_GREEN:
            hue = (red_gap - blue_gap) * 256 / range + 0x200;
            break;
        }
        if (hue < 0)
            hue += 0x600;
    }
    w = &g_scratch_work;
    w->hue = hue / 8;
    w->sat = sat;
    w->value = max;
}

void game_time_set(GameTime *game_time, int min, int sec, int frac)
{
    game_time->ticks = (((min * 60 + sec) * 100 + frac) << 12) + 0x1000;
    game_time->min = min;
    game_time->sec = sec;
    game_time->frac = frac;
    game_time->overflow = 0;
}
