/* @unit 8c0bd640-8c0bea40 -round=zero -speed */

typedef struct {
    int mode[2];                    /* 0x00 */
    unsigned char keys[2][8];       /* 0x08 */
    int noVibration;                /* 0x18 */
    int row;                        /* 0x1C */
    int last;                       /* 0x20 */
    int shown;                      /* 0x24 */
    int fade;                       /* 0x28 */
    int fadeStep;                   /* 0x2C */
    float turn;                     /* 0x30 */
} Setup;

typedef struct {
    int unk_00;
    char *text;                     /* 0x04 */
    int unk_08[7];
} Help;

typedef struct {
    int unk_00[4];
    float x, y;                     /* 0x10 */
    int unk_18[2];
    unsigned int color;             /* 0x20 */
} Label;

typedef struct {
    int unk_00[22];
    int font;                       /* 0x58 */
    int unk_5C[9];
    Help help[4];                /* 0x80 */
} Panel;

typedef struct {
    unsigned short held;
    unsigned short pressed;
    unsigned short unk_04;
    unsigned short repeat;
} Buttons;

typedef struct {
    unsigned char unk_0000[0x7878];
    Buttons buttons;                /* 0x7878 */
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
extern char g_option_string_fmt[], g_option_row_style, g_option_value_fmt[], g_default_setting_start_text[], g_pad_config_missing_button_text[], g_pad_config_text_style[];
extern char g_pad_config_warning_style[], g_pad_config_default_text_alternate_pad[], g_pad_config_error_style[], g_pad_config_insert_controller_text[];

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
extern void menu_draw_pulse_outline(float x, float y, float z, float w, float h, unsigned int color);
extern void menu_draw_arrows(float x, float y, float z, float w, float h, float gap, int buttons, int size, unsigned int color);
extern void option_draw_text_arrows(char *text, float x, float y, int corners, int priority);
extern void menu_message_draw(Help *help, int font, float x, float y);
extern void pad_config_draw_controller(int side, int kind, int button, int tilt, float turn);
extern void render_line_gradient(int *a, int *b, unsigned int c, unsigned int d, unsigned int e, int f);

#define CLAMP(to, v, a, b) { register int hi = b; to = v < zero ? zero : v > hi ? hi : v; }
#define WRAPLAST(to, v) to = v < zero ? last : v > last ? zero : v
#define WRAP(to, v, a, b) { register int hi = b; to = v < zero ? hi : v > hi ? zero : v; }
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
    register int cur;
    Pad *pad;
    register int v;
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
    Setup *s;
    int type;
    register Panel *g;
    register Buttons *b;
    int left;
    register float x;
    register Help *help;
    register float y;
    register int mode;
    register Label *label;
    register unsigned char *keys;
    unsigned char *k;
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
    s = g_pad_config;
    for (x = 60.0f, g = &g_option_menu, zero = 0, side = 0; side < 2; side++, pad++, s++, x += 320.0f) {
        port = g_player_ports[side];
        help = &g->help[side * 2];
        if (port >= 0) {
            type = g_system_port_types[port];
            if (type == 5)
                kind = 2;
            else if (type & 0x80)
                kind = 1;
            else
                kind = 0;
            remaining -= side + 1;
        } else
            kind = -1;
        if (SIGN(kind) != SIGN(s->last)) {
            if (kind == -1)
                s->fadeStep = 1;
            else
                s->fadeStep = -1;
        }
        v = s->fade + s->fadeStep;
        CLAMP(s->fade = fade, v, 0, 15);
        if (fade == 0 || fade == 15)
            s->fadeStep = 0;
        if (kind >= 0 && s->fade == 0) {
            b = &pad->buttons;
            held = b->held;
            repeat = b->repeat;
            pressed = b->pressed;
            if (pdVibMxIsReady(port * 6 + 1) || pdVibMxIsReady(port * 6 + 2))
                ready = 1;
            else {
                ready = 0;
                s->noVibration = 1;
            }
            if (kind != s->last)
                s->row = 0;
            row = s->row;
            last = 2;
            for (;;) {
                if (!((row == 1 && !ready) || (row == 0 && kind == 2)))
                    break;
                row++;
                WRAPLAST(row, row);
            }
            s->row = row;
            if (kind != 2)
                bad |= pad_config_store_keys(side, kind, s->keys[kind]);
            cur = -1;
            left = repeat & 0x800;
            right = repeat & 0x400;
            if (row == 0 && kind != 2 && s->mode[kind] == 3 && (held & 0x3fc)) {
                g_pad_config_input_delay = 2;
                held &= 0x3fc;
                switch (held) {
                case 0x200:
                    cur = 0;
                    break;
                case 0x100:
                    cur = 1;
                    break;
                case 0x80:
                    cur = 2;
                    break;
                case 0x40:
                    cur = 3;
                    break;
                case 0x20:
                    cur = 4;
                    break;
                case 0x10:
                    cur = 5;
                    break;
                case 8:
                    cur = 6;
                    if (s->turn > -0.3f)
                        s->turn -= 0.05f;
                    break;
                case 4:
                    cur = 7;
                    if (s->turn < 0.4f)
                        s->turn += 0.06f;
                    break;
                default:
                    cur = -1;
                    break;
                }
                if (cur >= 0) {
                    dir = left ? -1 : right ? 1 : 0;
                    if (dir) {
                        k = &s->keys[kind][cur];
                        dir += *k;
                        WRAP(*k, dir, 0, 11);
                        sound_play_se(3, 36, 0, side + 5);
                        g_system_settings_changed |= 1;
                    }
                }
            } else {
                if (g_pad_config_input_delay <= 0) {
                    if (pressed & 0x20) {
                        if (bad)
                            sound_play_se(3, 50, 0, side + 1);
                        result = -1;
                    }
                } else
                    g_pad_config_input_delay--;
                if (repeat & 0x2000)
                    dir = -1;
                else if (repeat & 0x1000)
                    dir = 1;
                else
                    dir = 0;
                if (dir) {
                    if (row == 0 && (unsigned char)bad)
                        sound_play_se(3, 50, 0, side + 3);
                    else {
                        sound_play_se(3, 35, 0, side + 3);
                        row += dir;
                        last = 2;
                        WRAPLAST(row, row);
                        for (;;) {
                if (!((row == 1 && !ready) || (row == 0 && kind == 2)))
                    break;
                            row += dir;
                            WRAPLAST(row, row);
                        }
                        s->row = row;
                    }
                }
                if (row == 0 && kind != 2) {
                    dir = left ? -1 : right ? 1 : 0;
                    mode = s->mode[kind];
                    if (dir) {
                        if (mode == 3 && (unsigned char)bad)
                            sound_play_se(3, 50, 0, side + 5);
                        else {
                            dir += s->mode[kind];
                            WRAP(s->mode[kind] = mode, dir, 0, 3);
                            sound_play_se(3, 36, 0, side + 5);
                        }
                        g_system_settings_changed |= 1;
                    }
                    if (mode == 3 && (pressed & 0x8000)) {
                        input_reset_custom_layout(side, kind);
                        from = input_get_button_layout(side, kind, 3);
                        k = s->keys[kind];
                        for (i = 0; i < 8; i++)
                            *k++ = *from++;
                        sound_play_se(3, 37, 0, side + 5);
                        g_system_settings_changed |= 1;
                    }
                } else if (row == 1) {
                    dir = left ? -1 : right ? 1 : 0;
                    if (dir) {
                        dir += s->noVibration;
                        WRAP(s->noVibration, dir, 0, 1);
                        sound_play_se(3, 36, 0, side + 5);
                        g_system_settings_changed |= 1;
                    }
                } else if (row == 2) {
                    if (pressed & 0x240) {
                        if (bad)
                            sound_play_se(3, 50, 0, side + 1);
                        result = -1;
                    }
                }
            }
            if (kind != 2)
                input_apply_button_layout(side, kind, s->mode[kind]);
            text_reset();
            text_printf(g_pad_config_text_style, 1.0f, 2, 7);
            if (kind != 2) {
                label = g_pad_config_button_labels[kind];
                if ((mode = s->mode[kind]) == 3)
                    keys = s->keys[kind];
                else
                    keys = input_get_button_layout(side, kind, mode);
                for (i = 0; i < 8; i++, label++, keys++) {
                    color = label->color;
                    if (i == cur && g_system_blink_8)
                        text_printf(&g_option_row_style, 240, 0xffe0e000, 1.1f);
                    else
                        text_printf(&g_option_row_style, 224, 0xffe0e0e0, 1.0f);
                    if (color) {
                        menu_draw_pulse_panel(label->x + x - 40.0f, label->y - 12.0f, 1.0f / 0.00064f, 80.0f, 24.0f, color);
                        text_printf_centered(label->x + x, label->y - 8.0f, g_option_string_fmt, g_pad_action_labels[*keys]);
                        text_printf_centered(label->x + x, label->y - 24.0f, g_pad_button_icon_texts[kind][i]);
                        if (i == cur) {
                            buttons = repeat;
                            color = 0xe0e01040;
                            menu_draw_pulse_outline(label->x + x, label->y, 1.0f / 0.00062f, 84.0f, 28.0f, 0xc03030e0);
                        } else {
                            buttons = 0;
                            color = 0xe000b0c0;
                        }
                        if (s->row == 0 && s->mode[kind] == 3)
                            menu_draw_arrows(label->x + x, label->y - 16.0f, 1.0f / 0.0006f, 40.0f, 8.0f, 16.0f, buttons, 12, color);
                    }
                }
            }
            names = g_pad_config_row_labels[0];
            for (i = 0, y = 330.0f; i < 3; i++, y += 22.0f) {
                if (i == s->row) {
                    text_printf(&g_option_row_style, 240, 0xffe0e000, 1.1f);
                    menu_draw_pulse_panel(x - 13.0f, y - 4.0f, 1.0f / 0.00064f, 226.0f, 24.0f, 0xc0008080);
                } else if ((i == 1 && !ready) || (i == 0 && kind == 2))
                    text_printf(&g_option_row_style, 224, 0xffe01040, 1.0f);
                else
                    text_printf(&g_option_row_style, 224, 0xffe0e0e0, 1.0f);
                text_set_position(x, y);
                text_printf(g_option_string_fmt, names[i]);
                if (i == 0) {
                    if (kind != 2)
                        text = g_pad_config_type_labels[s->mode[kind]];
                    else
                        text = g_pad_config_unavailable_labels[0];
                    text_printf(g_option_string_fmt, text);
                    if (i == s->row) {
                        if (s->mode[kind] == 3)
                            help[0].text = g_option_messages[42][lang];
                        else
                            help[0].text = g_option_messages[41][lang];
                        help[1].text = (&g_option_messages[s->mode[kind]][lang])[172];
                        option_draw_text_arrows(text, x, y, 12, 0);
                    }
                } else if (i == 1) {
                    if (!ready)
                        tint = 0xffe01040;
                    else if (s->noVibration)
                        tint = 0xff20e020;
                    else
                        tint = 0xffe0e0e0;
                    text_printf_centered(x + 180.0f, y, g_option_value_fmt, tint, g_vibration_yes_no_labels[s->noVibration]);
                    if (i == s->row) {
                        help[0].text = g_option_messages[47][lang];
                        help[1].text = (&g_option_messages[s->noVibration][lang])[192];
                        menu_draw_arrows(x + 180.0f, y + 8.0f, 1.0f / 0.00062f, 48.0f, 10.0f, 8.0f, 0, 12, 0xe0e00000);
                    }
                } else {
                    if (i == s->row) {
                        help[0].text = g_option_messages[50][lang];
                        help[1].text = 0;
                    }
                }
            }
            text_printf(g_pad_config_warning_style, 224, 1.0f);
            if ((unsigned char)bad && g_system_blink_16)
                text_printf_centered(x + 110.0f, 180.0f, g_pad_config_missing_button_text, 0xffe07010);
            if (s->row == 0 && s->mode[kind] == 3) {
                if (kind == 0)
                    text_printf_centered(x + 108.0f, 80.0f, g_default_setting_start_text, 0xff7070e0);
                else
                    text_printf_centered(x + 108.0f, 80.0f, g_pad_config_default_text_alternate_pad, 0xff7070e0);
            }
            if (g_help_text_enabled) {
                menu_message_draw(&help[0], g->font, g_menu_window_depth + 10.0f, 1.0f);
                menu_message_draw(&help[1], g->font, g_menu_window_depth + 10.0f, 1.0f);
            }
        } else
            held = 0;
        if (s->mode[kind] != 3 || s->row != 0)
            held = 0;
        s->turn *= 0.8f;
        switch (s->fadeStep) {
        case -1:
            shown = kind;
            break;
        case 0:
            shown = s->shown = kind;
            break;
        case 1:
            shown = s->shown;
            break;
        }
        if (shown != 2 && shown >= 0 && s->fade != 15)
            pad_config_draw_controller(side, shown, held, s->fade, s->turn);
        s->last = kind;
        bad <<= 8;
    }
    text_reset();
    text_printf(g_pad_config_error_style, 1.0f, 0xffe07010, 1);
    if (remaining == 3 && g_system_blink_16)
        text_printf_centered(320.0f, 240.0f, g_pad_config_insert_controller_text);
    render_line_gradient(g_pad_config_divider_line - 4, g_pad_config_divider_line, 0xffe0e0e0, 0xffe0e0e0, 0x20000000, 4);
    if (bad)
        result = 0;
    return result;
}
