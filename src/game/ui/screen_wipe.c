/* @unit 8c01c800-8c01cc60 -round=zero -speed */
#include "game/fighter.h"

extern MessageSlot g_message_slots[32];
typedef struct { float x, y, w, h; } Clip;
extern System g_system;
extern char k_fmt_message_line[];
extern char *mem_copy_aligned(char *dst, char *src, int n);
extern void text_printf(char *fmt, ...);
extern void kmSetPixelClipping(int x0, int y0, int x1, int y1);

void message_clear_all(void)
{
    int i;
    MessageSlot *p = g_message_slots;

    for (i = 0; i < 32; i++, p++)
        p->time = 0;
}

void message_add(int x, int y, int color, char *text, int time, int blink)
{
    int i;
    MessageSlot *p = g_message_slots;

    for (i = 0; i < 32; i++, p++) {
        if (p->time <= 0)
            goto found;
    }
    return;
found:
    mem_copy_aligned(p->text, text, 256);
    p->terminator = 0;
    p->time = time;
    p->x = x;
    p->y = y;
    p->color = color;
    p->blink = blink;
}

void message_draw_all(void) {
    int i;
    MessageSlot *p = g_message_slots;
    int color;
    for (i = 0; i < 32; i++, p++) {
        if (p->time > 0) {
            color = p->color;
            p->time--;
            switch (p->blink) {
            case 1:
                if (g_system.frame & 8)
                    goto next;
            }
            text_printf(k_fmt_message_line, (float) p->x, (float) p->y, 0.9f, color, p->text);
        }
        next:
        ;
    }
}

void screen_wipe_stop(void)
{
    g_system.wipe_active = g_system.wipe_time = 0;
    kmSetPixelClipping(0, 0, 640, 480);
}

void screen_wipe_start(float x, float y, float w, float h, float dw, float dh)
{
    g_system.wipe_x = x;
    g_system.wipe_y = y;
    g_system.wipe_width = 0.0f;
    g_system.wipe_height = 0.0f;
    g_system.wipe_target_width = w;
    g_system.wipe_target_height = h;
    g_system.wipe_width_step = dw;
    g_system.wipe_height_step = dh;
    g_system.wipe_active = 1;
    g_system.wipe_time = 0;
}

void screen_wipe_update(void)
{
    float v0;
    Clip r;
    int x0;
    int y0;
    int x1;
    float t;
    int y1;
    System *sys = &g_system;
    if (sys->wipe_active == 0)
        return;
    if (sys->paused)
        return;
    sys->wipe_width += sys->wipe_width_step;
    if (!(sys->wipe_width < sys->wipe_target_width)) {
        sys->wipe_width = sys->wipe_target_width;
        sys->wipe_width_step = 0.0f;
    }
    sys->wipe_height += sys->wipe_height_step;
    if (!(sys->wipe_height < sys->wipe_target_height)) {
        sys->wipe_height = sys->wipe_target_height;
        v0 = 0.0f;
        sys->wipe_height_step = v0;
    }
    r.x = ((sys->wipe_x - (sys->wipe_width / 2.0f)) < 640.0f) ? (sys->wipe_x - (sys->wipe_width / 2.0f)) : (640.0f);
    r.x = (r.x > 0.0f) ? (r.x) : (0.0f);
    r.y = (480.0f > (sys->wipe_y - (sys->wipe_height / 2.0f))) ? (sys->wipe_y - (sys->wipe_height / 2.0f)) : (480.0f);
    r.y = (r.y > 0.0f) ? (r.y) : (0.0f);
    r.w = sys->wipe_width;
    t = (r.x + r.w) - 640.0f;
    if (t > 0.0f)
        r.w -= t;
    r.h = sys->wipe_height;
    t = (r.y + r.h) - 480.0f;
    if (t > 0.0f)
        r.h = r.h - t;
    if ((r.w >= 640) && (r.h >= 480))
        sys->wipe_active = 0;
    x0 = r.x;
    x1 = r.x + r.w;
    y0 = r.y;
    y1 = r.y + r.h;
    kmSetPixelClipping(x0, y0, x1, y1);
    if (sys->wipe_time > 2)
        sys->screen_visible = 1;
    sys->wipe_time++;
}

void screen_wipe_start_preset(int type)
{
    switch (type) {
    case 0:
        screen_wipe_start(320.0f, 120.0f, 1280.0f, 960.0f, 21.333f, 8.0f);
        break;
    case 1:
        screen_wipe_start(320.0f, 120.0f, 1280.0f, 960.0f, 10.667f, 16.0f);
        break;
    case 2:
        screen_wipe_start(320.0f, 120.0f, 1280.0f, 960.0f, 640.0f, 8.0f);
        break;
    case 3:
        screen_wipe_start(320.0f, 120.0f, 1280.0f, 960.0f, 10.667f, 480.0f);
        break;
    case 4:
        screen_wipe_start(125.0f, 50.0f, 1280.0f, 960.0f, 10.667f, 16.0f);
        break;
    case 5:
        screen_wipe_start(515.0f, 185.5f, 1280.0f, 960.0f, 10.667f, 16.0f);
        break;
    default:
        screen_wipe_start(320.0f, 120.0f, 1280.0f, 960.0f, 10.667f, 8.0f);
        break;
    }
}
