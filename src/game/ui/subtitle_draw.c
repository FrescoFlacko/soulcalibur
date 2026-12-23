/* @unit 8c01e440-8c01e560 @fill NOP:00 -round=zero -speed */
#include "game/fighter.h"

extern GameState g_match;

typedef struct { float x, y, w, h, z; } Box;
extern char k_fmt_subtitle_text[];
extern void render_fill_box(Box *box, int color, int mode);
extern void text_printf_centered(float x, float y, char *fmt, ...);

void subtitle_draw(void)
{
    GameState *gs = &g_match;
    Box box;
    int n;
    int max;
    int color;

    switch (gs->scene) {
    case 4:
    case 5:
    case 3:
    case 2:
    case 16:
        return;
    }
    if (gs->subtitle_state != 1)
        return;
    max = 255;
    n = gs->subtitle_time * 4;
    n = n > max ? max : n;
    color = n << 24 | 0xe8e8e8;
    box.x = 0.0f;
    box.y = 402.0f;
    box.w = 640.0f;
    box.h = 34.0f;
    box.z = 1851.8519f;
    render_fill_box(&box, n / 2 << 24, 2);
    if (n > 0)
        text_printf_centered(320.0f, 410.0f, k_fmt_subtitle_text, color, 2000.00013f, 1, gs->subtitle_text);
    gs->subtitle_time++;
}
