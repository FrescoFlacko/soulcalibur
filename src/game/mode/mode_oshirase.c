/* @unit 8c03a900-8c03a9a0 @fill NOP:00 -round=zero -speed */
#include "game/fighter.h"

extern System g_system;
extern char g_stage_debug_name[];
extern char k_fmt_oshirase_message[];
extern void mode_change(int n);
extern void text_printf_centered(float x, float y, char *fmt, ...);

void mode_oshirase_init(void)
{
    mode_change(27);
}

void mode_oshirase_update(void)
{
    text_printf_centered(320.0f, 230.0f, k_fmt_oshirase_message, 1, 1.0f, 0xfff0f0f0, g_stage_debug_name);
    if (g_system.mode_time > 3)
        mode_change(g_system.return_mode);
}
