/* @unit 8c03a900-8c03a9a0 @fill NOP:00 -round=zero -speed */
/* Mode OSHIRASE ("notice"): shows a line of text for a moment. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

extern System g_system;
extern char g_stage_debug_name[];
extern char k_fmt_oshirase_message[];
extern void mode_change(int n);
extern void text_printf_centered(float x, float y, char *fmt, ...);

void mode_oshirase_init(void)
{
    mode_change(SC_MODE_NOTICE);
}

#define MESSAGE_Y 230.0f
#define MESSAGE_COLOR 0xfff0f0f0
#define MESSAGE_FRAMES 3

void mode_oshirase_update(void)
{
    text_printf_centered(SC_VIEW_CENTER_X, MESSAGE_Y, k_fmt_oshirase_message, 1, 1.0f,
                         MESSAGE_COLOR, g_stage_debug_name);
    if (g_system.mode_time > MESSAGE_FRAMES)
        mode_change(g_system.return_mode);
}
