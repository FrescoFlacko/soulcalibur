/* @unit 8c0e89e0-8c0e8e80 -round=zero -speed */
/* Character select: the timer, the "select your character" prompt and the mode name. */
#include "game/sc_ui_defs.h"

typedef struct {
    unsigned char unk_000[0xAC];
    int tick;
    unsigned char unk_0B0[0x68];
    int paused;
} SystemWork;

extern SystemWork g_system;
extern int g_mission_cursor_x;
extern char g_select_timer_style[], g_select_timer_color_style[], g_select_scale_fmt[],
    g_select_two_digit_fmt[];
extern char g_select_prompt_font_code[], g_select_prompt_shadow_style[],
    g_select_prompt_scale_style[], g_select_prompt_alpha_fmt[];
extern char g_select_prompt_line_select_text[], g_select_prompt_line_your_text[],
    g_select_prompt_line_character_text[], g_select_prompt_front_style[];
extern float math_sin_turns(float a);
extern void text_printf(char *fmt, ...);
extern void text_set_proportional(int n);
extern void text_printf_centered(float x, float y, char *fmt, ...);

typedef struct {
    char unk_00[0x6C];
    int flags;
    char unk_70[0x9C - 0x70];
} Pick;

typedef struct {
    Pick pick[2];
} Select;

extern Select g_mode_work;

typedef struct {
    unsigned char unk_00[0x64];
    int rule;
} Mode;

extern int g_match_rule;
extern Mode g_match;
extern int g_system_tick;
extern int g_system_select_data_ready;
extern char *g_mode_name_table[];
extern char g_select_string_fmt[];
extern char g_select_mode_name_style[];
extern void text_set_alpha(unsigned int color, int a);
extern float text_measure(char *fmt, ...);

void select_draw_timer(void)
{
    int seconds = g_mission_cursor_x / 120;

    text_printf(g_select_timer_style, 100.0f);
    text_printf(g_select_timer_color_style, 9, 255);
    text_printf(g_select_scale_fmt, 1.0f);
    text_printf_centered(SC_SCREEN_CENTER_X, 220.0f, g_select_two_digit_fmt, seconds);
}

void select_draw_prompt(void)
{
    float phase;
    float levels[3];
    int i;

    if (g_system.paused == -1)
        phase = 1.171875f;
    else
        phase = (float)g_system.tick * 0.01953125f;
    for (i = 0; i < 3; i++)
        levels[i] = math_sin_turns(phase - (float)i * 0.1953125f) * 0.3f + 0.7f;
    text_printf(g_select_prompt_font_code);
    text_printf(g_select_prompt_shadow_style, 4, 32, 4);
    text_printf(g_select_prompt_scale_style, 1.0f, 0, 100.0f);
    text_set_proportional(1);
    text_printf(g_select_prompt_alpha_fmt, (unsigned char)(levels[0] * 32.0f));
    text_printf_centered(324.0f, 100.0f, g_select_prompt_line_select_text);
    text_printf(g_select_prompt_alpha_fmt, (unsigned char)(levels[1] * 32.0f));
    text_printf_centered(324.0f, 116.0f, g_select_prompt_line_your_text);
    text_printf(g_select_prompt_alpha_fmt, (unsigned char)(levels[2] * 32.0f));
    text_printf_centered(324.0f, 132.0f, g_select_prompt_line_character_text);
    text_printf(g_select_prompt_front_style, 6, 150.0f);
    text_printf(g_select_prompt_alpha_fmt, (unsigned char)(levels[0] * 192.0f));
    text_printf_centered(SC_SCREEN_CENTER_X, 96.0f, g_select_prompt_line_select_text);
    text_printf(g_select_prompt_alpha_fmt, (unsigned char)(levels[1] * 192.0f));
    text_printf_centered(SC_SCREEN_CENTER_X, 112.0f, g_select_prompt_line_your_text);
    text_printf(g_select_prompt_alpha_fmt, (unsigned char)(levels[2] * 192.0f));
    text_printf_centered(SC_SCREEN_CENTER_X, 128.0f, g_select_prompt_line_character_text);
    text_set_proportional(0);
}

void select_draw_mode_name(void)
{
    Select *select = &g_mode_work;
    int side;
    char *name;
    float y;
    unsigned char alpha;

    if (g_match_rule == SC_RULE_ARCADE)
        return;
    if (g_mode_work.pick[0].flags & 4) {
        if (g_mode_work.pick[1].flags & 4)
            return;
        side = 1;
    } else
        side = 0;
    text_set_proportional(1);
    name = g_mode_name_table[g_match.rule];
    text_measure(g_select_string_fmt, name);
    text_printf(g_select_mode_name_style, 0, 255, 0.1f);
    if (g_system_select_data_ready)
        y = 150.0f;
    else
        y = 150.0f;
    alpha = math_sin_turns(g_system_tick / 150.0f) * 120.0f + 120.0f;
    text_set_alpha(SC_BLEND_ADD, alpha);
    text_printf_centered(side * 320.0f - side * 40.0f + 180.0f, y, g_select_string_fmt, name);
}
