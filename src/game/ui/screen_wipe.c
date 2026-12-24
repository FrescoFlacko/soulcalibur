/* @unit 8c01c800-8c01cc60 -round=zero -speed */
/* Wipe that opens a window on the screen; also the queue of messages. */
#include "game/fighter.h"
#include "game/sc_ui_defs.h"

#define MESSAGE_SLOTS 32
#define MESSAGE_LENGTH 256
#define BLINK_BIT 8
#define WIPE_WIDTH 1280.0f /* twice the screen, so that the edges start outside */
#define WIPE_HEIGHT 960.0f
#define WIPE_CENTER_Y 120.0f
#define WIPE_SPEED 10.667f

extern MessageSlot g_message_slots[32];
typedef struct {
    float x, y, w, h;
} Clip;
extern System g_system;
extern char k_fmt_message_line[];
extern char *mem_copy_aligned(char *dst, char *src, int n);
extern void text_printf(char *fmt, ...);
extern void kmSetPixelClipping(int x0, int y0, int x1, int y1);

void message_clear_all(void)
{
    int i;
    MessageSlot *message_slot = g_message_slots;

    for (i = 0; i < MESSAGE_SLOTS; i++, message_slot++)
        message_slot->time = 0;
}

void message_add(int x, int y, int color, char *text, int time, int blink)
{
    int i;
    MessageSlot *message_slot = g_message_slots;

    for (i = 0; i < MESSAGE_SLOTS; i++, message_slot++) {
        if (message_slot->time <= 0)
            goto found;
    }
    return;
found:
    mem_copy_aligned(message_slot->text, text, MESSAGE_LENGTH);
    message_slot->terminator = 0;
    message_slot->time = time;
    message_slot->x = x;
    message_slot->y = y;
    message_slot->color = color;
    message_slot->blink = blink;
}

void message_draw_all(void)
{
    int i;
    MessageSlot *message_slot = g_message_slots;
    int color;
    for (i = 0; i < MESSAGE_SLOTS; i++, message_slot++) {
        if (message_slot->time > 0) {
            color = message_slot->color;
            message_slot->time--;
            switch (message_slot->blink) {
            case 1:
                if (g_system.frame & BLINK_BIT)
                    goto next;
            }
            text_printf(k_fmt_message_line, (float)message_slot->x, (float)message_slot->y, 0.9f,
                        color, message_slot->text);
        }
    next:;
    }
}

void screen_wipe_stop(void)
{
    g_system.wipe_active = g_system.wipe_time = 0;
    kmSetPixelClipping(0, 0, SC_SCREEN_WIDTH, SC_SCREEN_HEIGHT);
}

void screen_wipe_start(float x, float y, float width, float height, float width_step,
                       float height_step)
{
    g_system.wipe_x = x;
    g_system.wipe_y = y;
    g_system.wipe_width = 0.0f;
    g_system.wipe_height = 0.0f;
    g_system.wipe_target_width = width;
    g_system.wipe_target_height = height;
    g_system.wipe_width_step = width_step;
    g_system.wipe_height_step = height_step;
    g_system.wipe_active = 1;
    g_system.wipe_time = 0;
}

void screen_wipe_update(void)
{
    float stopped;
    Clip clip;
    int left;
    int top;
    int right;
    float excess;
    int bottom;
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
        stopped = 0.0f;
        sys->wipe_height_step = stopped;
    }
    clip.x = ((sys->wipe_x - (sys->wipe_width / 2.0f)) < SC_SCREEN_WIDTH_F)
                 ? (sys->wipe_x - (sys->wipe_width / 2.0f))
                 : (SC_SCREEN_WIDTH_F);
    clip.x = (clip.x > 0.0f) ? (clip.x) : (0.0f);
    clip.y = (SC_SCREEN_HEIGHT_F > (sys->wipe_y - (sys->wipe_height / 2.0f)))
                 ? (sys->wipe_y - (sys->wipe_height / 2.0f))
                 : (SC_SCREEN_HEIGHT_F);
    clip.y = (clip.y > 0.0f) ? (clip.y) : (0.0f);
    clip.w = sys->wipe_width;
    excess = (clip.x + clip.w) - SC_SCREEN_WIDTH_F;
    if (excess > 0.0f)
        clip.w -= excess;
    clip.h = sys->wipe_height;
    excess = (clip.y + clip.h) - SC_SCREEN_HEIGHT_F;
    if (excess > 0.0f)
        clip.h = clip.h - excess;
    if ((clip.w >= SC_SCREEN_WIDTH) && (clip.h >= SC_SCREEN_HEIGHT))
        sys->wipe_active = 0;
    left = clip.x;
    right = clip.x + clip.w;
    top = clip.y;
    bottom = clip.y + clip.h;
    kmSetPixelClipping(left, top, right, bottom);
    if (sys->wipe_time > 2)
        sys->screen_visible = 1;
    sys->wipe_time++;
}

void screen_wipe_start_preset(int type)
{
    switch (type) {
    case 0:
        screen_wipe_start(SC_SCREEN_CENTER_X, WIPE_CENTER_Y, WIPE_WIDTH, WIPE_HEIGHT, 21.333f,
                          8.0f);
        break;
    case 1:
        screen_wipe_start(SC_SCREEN_CENTER_X, WIPE_CENTER_Y, WIPE_WIDTH, WIPE_HEIGHT, WIPE_SPEED,
                          16.0f);
        break;
    case 2:
        screen_wipe_start(SC_SCREEN_CENTER_X, WIPE_CENTER_Y, WIPE_WIDTH, WIPE_HEIGHT,
                          SC_SCREEN_WIDTH_F, 8.0f);
        break;
    case 3:
        screen_wipe_start(SC_SCREEN_CENTER_X, WIPE_CENTER_Y, WIPE_WIDTH, WIPE_HEIGHT, WIPE_SPEED,
                          SC_SCREEN_HEIGHT_F);
        break;
    case 4:
        screen_wipe_start(125.0f, 50.0f, WIPE_WIDTH, WIPE_HEIGHT, WIPE_SPEED, 16.0f);
        break;
    case 5:
        screen_wipe_start(515.0f, 185.5f, WIPE_WIDTH, WIPE_HEIGHT, WIPE_SPEED, 16.0f);
        break;
    default:
        screen_wipe_start(SC_SCREEN_CENTER_X, WIPE_CENTER_Y, WIPE_WIDTH, WIPE_HEIGHT, WIPE_SPEED,
                          8.0f);
        break;
    }
}
