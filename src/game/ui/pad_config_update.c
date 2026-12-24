/* @unit 8c0bd640-8c0bea40 -round=zero -speed */
/* Options: the pad settings page. */
#include "game/sc_ui_defs.h"

#define BUTTONS_PER_PAD 8
#define LAYOUT_CUSTOM 3 /* the layout the player made */
#define CHOSEN_ROW_COLOR 0xffe0e000
#define CHOSEN_ROW_SCALE 1.1f
#define OFF_ROW_COLOR 0xffe01040
#define ALLOWED_COLOR 0xff20e020
#define WARNING_COLOR 0xffe07010
#define HINT_COLOR 0xff7070e0
#define PANEL_DEPTH (1.0f / 0.00064f)
#define OUTLINE_DEPTH (1.0f / 0.00062f)
#define ROW_ALPHA 224
#define CHOSEN_ROW_ALPHA 240
#define ROW_STEP 22.0f
#define OPTION_ROWS 3
#define FADE_MAX 15
#define TURN_LEFT_MAX -0.3f /* how far the shown pad turns */
#define TURN_RIGHT_MAX 0.4f

typedef struct {
    int mode[2]; /* 0x00 */
    unsigned char keys[2][8]; /* 0x08 */
    int noVibration; /* 0x18 */
    int row; /* 0x1C */
    int last; /* 0x20 */
    int shown; /* 0x24 */
    int fade; /* 0x28 */
    int fadeStep; /* 0x2C */
    float turn; /* 0x30 */
} Setup;

typedef struct {
    int unk_00;
    char *text; /* 0x04 */
    int unk_08[7];
} Help;

typedef struct {
    int unk_00[4];
    float x, y; /* 0x10 */
    int unk_18[2];
    unsigned int color; /* 0x20 */
} Label;

typedef struct {
    int unk_00[22];
    int font; /* 0x58 */
    int unk_5C[9];
    Help help[4]; /* 0x80 */
} Panel;

typedef struct {
    unsigned short held;
    unsigned short pressed;
    unsigned short unk_04;
    unsigned short repeat;
} Buttons;

typedef struct {
    unsigned char unk_0000[0x7878];
    Buttons buttons; /* 0x7878 */
    unsigned char unk_7880[0x86dc - 0x7880];
} Pad;

extern Setup g_pad_config[];
extern char *g_pad_button_icon_texts[2][8];
extern char *g_option_messages[][4];
extern Label g_pad_config_button_labels[2][8];
extern char *g_pad_config_row_labels[][3];
extern char *g_vibration_yes_no_labels[];
extern char *g_pad_action_labels[];
extern char *g_pad_config_type_labels[];
extern char *g_pad_config_unavailable_labels[];
extern int g_pad_config_input_delay;
extern int g_pad_config_divider_line[];
extern Panel g_option_menu;
extern Pad g_fighters[];
extern unsigned char g_system_port_types[];
extern int g_system_blink_8;
extern int g_system_blink_16;
extern int g_system_language;
extern int g_system_settings_changed;
extern int g_help_text_enabled;
extern float g_menu_window_depth;
extern short g_player_ports[];
extern char g_option_string_fmt[], g_option_row_style, g_option_value_fmt[],
    g_default_setting_start_text[], g_pad_config_missing_button_text[], g_pad_config_text_style[];
extern char g_pad_config_warning_style[], g_pad_config_default_text_alternate_pad[],
    g_pad_config_error_style[], g_pad_config_insert_controller_text[];

extern int pdVibMxIsReady(int port);
extern int pad_config_store_keys(int side, int kind, unsigned char *keys);
extern void sound_play_se(int kind, int number, int pitch, int player);
extern void input_reset_custom_layout(int side, int kind);
extern unsigned char *input_get_button_layout(int side, int kind, int mode);
extern void input_apply_button_layout(int side, int kind, int mode);
extern void text_reset(void);
extern void text_set_position(float x, float y);
extern void text_printf(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void menu_draw_pulse_panel(float x, float y, float z, float w, float h, unsigned int color);
extern void menu_draw_pulse_outline(float x, float y, float z, float w, float h,
                                    unsigned int color);
extern void menu_draw_arrows(float x, float y, float z, float w, float h, float gap, int buttons,
                             int size, unsigned int color);
extern void option_draw_text_arrows(char *text, float x, float y, int corners, int priority);
extern void menu_message_draw(Help *help, int font, float x, float y);
extern void pad_config_draw_controller(int side, int kind, int button, int tilt, float turn);
extern void render_line_gradient(int *a, int *b, unsigned int c, unsigned int d, unsigned int e,
                                 int f);

#define CLAMP(to, v, a, b)                      \
    {                                           \
        register int hi = b;                    \
        to = v < zero ? zero : v > hi ? hi : v; \
    }
#define WRAPLAST(to, v) to = v < zero ? last : v > last ? zero : v
#define WRAP(to, v, a, b)                       \
    {                                           \
        register int hi = b;                    \
        to = v < zero ? hi : v > hi ? zero : v; \
    }
#define SIGN(v) ((v) < 0 ? -1 : 1)
#define STEP(pad, minus, plus) ((pad) & (minus) ? -1 : (pad) & (plus) ? 1 : 0)

/* Controller settings screen: button assignments and vibration for both players. */
int pad_config_update(void)
{
    register int side;
    register int port;
    register int ready;
    register int row;
    register int dir;
    register int current;
    Pad *pad;
    register int new_fade;
    register int i;
    int shown;
    int remaining;
    register int last;
    register int lang;
    int right;
    register unsigned int held;
    unsigned int bad;
    register unsigned int pressed;
    register int fade;
    register unsigned int color;
    int kind;
    register char **names;
    int buttons;
    Setup *setup;
    int type;
    register Panel *panel;
    register Buttons *pressed_buttons;
    int left;
    register float x;
    register Help *help;
    register float y;
    register int mode;
    register Label *label;
    register unsigned char *keys;
    unsigned char *key;
    char *text;
    unsigned int tint;
    register int zero;
    int result;
    unsigned char *from;
    unsigned int repeat;

    bad = 0;
    remaining = 3;
    result = 0;
    lang = g_system_language - 1;
    pad = g_fighters;
    setup = g_pad_config;
    for (x = 60.0f, panel = &g_option_menu, zero = 0, side = 0; side < 2;
         side++, pad++, setup++, x += 320.0f) {
        port = g_player_ports[side];
        help = &panel->help[side * 2];
        /* Which kind of controller is there: 0 pad, 1 arcade stick, 2 keyboard, -1 none. */
        if (port >= 0) {
            type = g_system_port_types[port];
            if (type == SC_DEVICE_KEYBOARD)
                kind = 2;
            else if (type & SC_DEVICE_STICK_LAYOUT)
                kind = 1;
            else
                kind = 0;
            remaining -= side + 1;
        } else
            kind = -1;
        if (SIGN(kind) != SIGN(setup->last)) {
            if (kind == -1)
                setup->fadeStep = 1;
            else
                setup->fadeStep = -1;
        }
        new_fade = setup->fade + setup->fadeStep;
        CLAMP(setup->fade = fade, new_fade, 0, FADE_MAX);
        if (fade == 0 || fade == FADE_MAX)
            setup->fadeStep = 0;
        if (kind >= 0 && setup->fade == 0) {
            pressed_buttons = &pad->buttons;
            held = pressed_buttons->held;
            repeat = pressed_buttons->repeat;
            pressed = pressed_buttons->pressed;
            if (pdVibMxIsReady(port * 6 + 1) || pdVibMxIsReady(port * 6 + 2))
                ready = 1;
            else {
                ready = 0;
                setup->noVibration = 1;
            }
            if (kind != setup->last)
                setup->row = 0;
            row = setup->row;
            last = 2;
            for (;;) {
                if (!((row == 1 && !ready) || (row == 0 && kind == 2)))
                    break;
                row++;
                WRAPLAST(row, row);
            }
            setup->row = row;
            if (kind != 2)
                bad |= pad_config_store_keys(side, kind, setup->keys[kind]);
            current = -1;
            left = repeat & SC_PAD_LEFT;
            right = repeat & SC_PAD_RIGHT;
            /* Own layout: hold a button and press left or right to change what it does. */
            if (row == 0 && kind != 2 && setup->mode[kind] == LAYOUT_CUSTOM &&
                (held & SC_PAD_BUTTONS)) {
                g_pad_config_input_delay = 2;
                held &= SC_PAD_BUTTONS;
                switch (held) {
                case SC_PAD_X:
                    current = 0;
                    break;
                case SC_PAD_Y:
                    current = 1;
                    break;
                case SC_PAD_Z:
                    current = 2;
                    break;
                case SC_PAD_A:
                    current = 3;
                    break;
                case SC_PAD_B:
                    current = 4;
                    break;
                case SC_PAD_C:
                    current = 5;
                    break;
                case SC_PAD_R:
                    current = 6;
                    if (setup->turn > TURN_LEFT_MAX)
                        setup->turn -= 0.05f;
                    break;
                case SC_PAD_L:
                    current = 7;
                    if (setup->turn < TURN_RIGHT_MAX)
                        setup->turn += 0.06f;
                    break;
                default:
                    current = -1;
                    break;
                }
                if (current >= 0) {
                    dir = left ? -1 : right ? 1 : 0;
                    if (dir) {
                        key = &setup->keys[kind][current];
                        dir += *key;
                        WRAP(*key, dir, 0, 11);
                        sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_2P, 0,
                                      side + SC_SE_VOICE_DECIDE_1P);
                        g_system_settings_changed |= 1;
                    }
                }
            } else {
                if (g_pad_config_input_delay <= 0) {
                    if (pressed & SC_PAD_CANCEL) {
                        if (bad)
                            sound_play_se(SC_SE_BANK_MENU, SC_SE_REFUSED, 0, side + 1);
                        result = -1;
                    }
                } else
                    g_pad_config_input_delay--;
                if (repeat & SC_PAD_UP)
                    dir = -1;
                else if (repeat & SC_PAD_DOWN)
                    dir = 1;
                else
                    dir = 0;
                if (dir) {
                    if (row == 0 && (unsigned char)bad)
                        sound_play_se(SC_SE_BANK_MENU, SC_SE_REFUSED, 0,
                                      side + SC_SE_VOICE_CURSOR_1P);
                    else {
                        sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_1P, 0,
                                      side + SC_SE_VOICE_CURSOR_1P);
                        row += dir;
                        last = 2;
                        WRAPLAST(row, row);
                        for (;;) {
                            if (!((row == 1 && !ready) || (row == 0 && kind == 2)))
                                break;
                            row += dir;
                            WRAPLAST(row, row);
                        }
                        setup->row = row;
                    }
                }
                /* The rows: 0 layout, 1 vibration, 2 back. */
                if (row == 0 && kind != 2) {
                    dir = left ? -1 : right ? 1 : 0;
                    mode = setup->mode[kind];
                    if (dir) {
                        if (mode == LAYOUT_CUSTOM && (unsigned char)bad)
                            sound_play_se(SC_SE_BANK_MENU, SC_SE_REFUSED, 0,
                                          side + SC_SE_VOICE_DECIDE_1P);
                        else {
                            dir += setup->mode[kind];
                            WRAP(setup->mode[kind] = mode, dir, 0, 3);
                            sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_2P, 0,
                                          side + SC_SE_VOICE_DECIDE_1P);
                        }
                        g_system_settings_changed |= 1;
                    }
                    if (mode == LAYOUT_CUSTOM && (pressed & SC_PAD_START)) {
                        input_reset_custom_layout(side, kind);
                        from = input_get_button_layout(side, kind, LAYOUT_CUSTOM);
                        key = setup->keys[kind];
                        for (i = 0; i < BUTTONS_PER_PAD; i++)
                            *key++ = *from++;
                        sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0,
                                      side + SC_SE_VOICE_DECIDE_1P);
                        g_system_settings_changed |= 1;
                    }
                } else if (row == 1) {
                    dir = left ? -1 : right ? 1 : 0;
                    if (dir) {
                        dir += setup->noVibration;
                        WRAP(setup->noVibration, dir, 0, 1);
                        sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_2P, 0,
                                      side + SC_SE_VOICE_DECIDE_1P);
                        g_system_settings_changed |= 1;
                    }
                } else if (row == 2) {
                    if (pressed & SC_PAD_DECIDE) {
                        if (bad)
                            sound_play_se(SC_SE_BANK_MENU, SC_SE_REFUSED, 0, side + 1);
                        result = -1;
                    }
                }
            }
            if (kind != 2)
                input_apply_button_layout(side, kind, setup->mode[kind]);
            text_reset();
            text_printf(g_pad_config_text_style, 1.0f, 2, 7);
            if (kind != 2) {
                label = g_pad_config_button_labels[kind];
                if ((mode = setup->mode[kind]) == LAYOUT_CUSTOM)
                    keys = setup->keys[kind];
                else
                    keys = input_get_button_layout(side, kind, mode);
                for (i = 0; i < BUTTONS_PER_PAD; i++, label++, keys++) {
                    color = label->color;
                    if (i == current && g_system_blink_8)
                        text_printf(&g_option_row_style, CHOSEN_ROW_ALPHA, CHOSEN_ROW_COLOR,
                                    CHOSEN_ROW_SCALE);
                    else
                        text_printf(&g_option_row_style, ROW_ALPHA, SC_COLOR_LIGHT_GREY, 1.0f);
                    if (color) {
                        menu_draw_pulse_panel(label->x + x - 40.0f, label->y - 12.0f, PANEL_DEPTH,
                                              80.0f, 24.0f, color);
                        text_printf_centered(label->x + x, label->y - 8.0f, g_option_string_fmt,
                                             g_pad_action_labels[*keys]);
                        text_printf_centered(label->x + x, label->y - 24.0f,
                                             g_pad_button_icon_texts[kind][i]);
                        if (i == current) {
                            buttons = repeat;
                            color = 0xe0e01040;
                            menu_draw_pulse_outline(label->x + x, label->y, OUTLINE_DEPTH, 84.0f,
                                                    28.0f, 0xc03030e0);
                        } else {
                            buttons = 0;
                            color = 0xe000b0c0;
                        }
                        if (setup->row == 0 && setup->mode[kind] == LAYOUT_CUSTOM)
                            menu_draw_arrows(label->x + x, label->y - 16.0f, 1.0f / 0.0006f, 40.0f,
                                             8.0f, 16.0f, buttons, 12, color);
                    }
                }
            }
            names = g_pad_config_row_labels[0];
            for (i = 0, y = 330.0f; i < OPTION_ROWS; i++, y += ROW_STEP) {
                if (i == setup->row) {
                    text_printf(&g_option_row_style, CHOSEN_ROW_ALPHA, CHOSEN_ROW_COLOR,
                                CHOSEN_ROW_SCALE);
                    menu_draw_pulse_panel(x - 13.0f, y - 4.0f, PANEL_DEPTH, 226.0f, 24.0f,
                                          0xc0008080);
                } else if ((i == 1 && !ready) || (i == 0 && kind == 2))
                    text_printf(&g_option_row_style, ROW_ALPHA, OFF_ROW_COLOR, 1.0f);
                else
                    text_printf(&g_option_row_style, ROW_ALPHA, SC_COLOR_LIGHT_GREY, 1.0f);
                text_set_position(x, y);
                text_printf(g_option_string_fmt, names[i]);
                if (i == 0) {
                    if (kind != 2)
                        text = g_pad_config_type_labels[setup->mode[kind]];
                    else
                        text = g_pad_config_unavailable_labels[0];
                    text_printf(g_option_string_fmt, text);
                    if (i == setup->row) {
                        if (setup->mode[kind] == LAYOUT_CUSTOM)
                            help[0].text = g_option_messages[42][lang];
                        else
                            help[0].text = g_option_messages[41][lang];
                        help[1].text = (&g_option_messages[setup->mode[kind]][lang])[172];
                        option_draw_text_arrows(text, x, y, 12, 0);
                    }
                } else if (i == 1) {
                    if (!ready)
                        tint = OFF_ROW_COLOR;
                    else if (setup->noVibration)
                        tint = ALLOWED_COLOR;
                    else
                        tint = SC_COLOR_LIGHT_GREY;
                    text_printf_centered(x + 180.0f, y, g_option_value_fmt, tint,
                                         g_vibration_yes_no_labels[setup->noVibration]);
                    if (i == setup->row) {
                        help[0].text = g_option_messages[47][lang];
                        help[1].text = (&g_option_messages[setup->noVibration][lang])[192];
                        menu_draw_arrows(x + 180.0f, y + 8.0f, OUTLINE_DEPTH, 48.0f, 10.0f, 8.0f, 0,
                                         12, 0xe0e00000);
                    }
                } else {
                    if (i == setup->row) {
                        help[0].text = g_option_messages[50][lang];
                        help[1].text = 0;
                    }
                }
            }
            text_printf(g_pad_config_warning_style, ROW_ALPHA, 1.0f);
            if ((unsigned char)bad && g_system_blink_16)
                text_printf_centered(x + 110.0f, 180.0f, g_pad_config_missing_button_text,
                                     WARNING_COLOR);
            if (setup->row == 0 && setup->mode[kind] == LAYOUT_CUSTOM) {
                if (kind == 0)
                    text_printf_centered(x + 108.0f, 80.0f, g_default_setting_start_text,
                                         HINT_COLOR);
                else
                    text_printf_centered(x + 108.0f, 80.0f, g_pad_config_default_text_alternate_pad,
                                         HINT_COLOR);
            }
            if (g_help_text_enabled) {
                menu_message_draw(&help[0], panel->font, g_menu_window_depth + 10.0f, 1.0f);
                menu_message_draw(&help[1], panel->font, g_menu_window_depth + 10.0f, 1.0f);
            }
        } else
            held = 0;
        if (setup->mode[kind] != LAYOUT_CUSTOM || setup->row != 0)
            held = 0;
        setup->turn *= 0.8f;
        switch (setup->fadeStep) {
        case -1:
            shown = kind;
            break;
        case 0:
            shown = setup->shown = kind;
            break;
        case 1:
            shown = setup->shown;
            break;
        }
        if (shown != 2 && shown >= 0 && setup->fade != FADE_MAX)
            pad_config_draw_controller(side, shown, held, setup->fade, setup->turn);
        setup->last = kind;
        bad <<= 8;
    }
    text_reset();
    text_printf(g_pad_config_error_style, 1.0f, WARNING_COLOR, 1);
    if (remaining == 3 && g_system_blink_16)
        text_printf_centered(SC_SCREEN_CENTER_X, SC_SCREEN_CENTER_Y,
                             g_pad_config_insert_controller_text);
    render_line_gradient(g_pad_config_divider_line - 4, g_pad_config_divider_line,
                         SC_COLOR_LIGHT_GREY, SC_COLOR_LIGHT_GREY, 0x20000000, 4);
    if (bad)
        result = 0;
    return result;
}
