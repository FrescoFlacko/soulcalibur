/* @unit 8c0a1da0-8c0a30a0 -round=zero -speed */

typedef struct { float x, y, width, height, z; } Band;
typedef union {
    unsigned int value;
    struct { unsigned char blue, green, red, alpha; } part;
} Colour;

typedef struct {
    int pad;                        /* 1 when the names are a joystick's */
    char glyph[4];
    unsigned int colour[4];
    unsigned int shadow[4];
} ButtonNames;

extern ButtonNames g_cmdlist_button_glyphs;
extern unsigned char g_system_port_types[];
extern unsigned short g_button_map[][8], g_button_map_second[][8];
extern unsigned short g_cmdlist_action_button_masks[];
extern char g_cmdlist_button_letters[];
extern unsigned int g_cmdlist_button_shadow_colors[], g_cmdlist_button_glyph_colors[];
extern int input_get_player_port(int player);
extern void render_gradient_box(Band *band, unsigned int *colours, int mode, int flags);
typedef struct {
    unsigned char font, space, mode, alpha, unk_04, unk_05, last_mode, unk_07;
    int color;
    float x, y, z;                      /* 0x0C */
} Print;
typedef struct { int unk_00, unk_04, unk_08; float size; } Font;
typedef struct { char unk_0000[23876]; int unk_5D44; char unk_5D48[0x86DC - 23880]; } Body;

extern Print g_text_state;
extern Font g_text_layout;
extern int g_command_button_display;
extern struct { int move_family; char unk_04[0x86DC - 4]; } g_fighters_move_family[];
extern short g_cmdlist_player_side;
extern char *g_cmdlist_condition_texts[], *g_cmdlist_missing_text;
extern char g_cmdlist_direction_mirror_map[], g_cmdlist_direction_opposite_map[], g_cmdlist_command_style_fmt[], g_cmdlist_plus_measure_fmt[], g_cmdlist_or_measure_fmt[], g_cmdlist_word_measure_style[],
    g_cmdlist_buffer_measure_style[], g_cmdlist_direction_fmt[], g_cmdlist_plus_fmt[], g_cmdlist_star_fmt[], g_cmdlist_comma_fmt[], g_cmdlist_or_fmt[], g_cmdlist_word_shadow_fmt[],
    g_cmdlist_word_fmt[], g_cmdlist_buffer_shadow_style[], g_cmdlist_buffer_style[], g_cmdlist_direction_wide_fmt[], g_cmdlist_direction_narrow_fmt[], g_cmdlist_text_restore_style[];
extern int text_parse_int(char **text);
extern void text_printf(char *format, ...);
extern void text_reset(void);
extern void text_set_scale(float scale);
extern float text_measure(char *format, ...);
extern float text_draw_char(float x, float y, float z, float sx, float sy, char ch, unsigned color, unsigned back);

void cmdlist_draw_panel(Band *rect, unsigned int colour, unsigned int edge)
{
    Colour top, side;
    Band band;
    unsigned int colours[4];
    Band *b = &band;

    top.value = colour;
    side.value = edge;
    colours[0] = colours[1] = colours[2] = colours[3] = top.value;
    *b = *rect;
    render_gradient_box(b, colours, 2, 0x0C000000);
    b->z *= 1.05f;
    top.part.red >>= 1;
    top.part.green >>= 1;
    top.part.blue >>= 1;
    colours[0] = colours[1] = top.value;
    colours[2] = colours[3] = 0xFFD8D8D8;
    b->height = 3.0f;
    b->y -= 3.0f;
    render_gradient_box(b, colours, 2, 0x0C000000);
    colours[1] = colours[3] = 0xFFD8D8D8;
    b->width = 2.0f;
    b->height = rect->height + 3.5f;
    b->x -= 2.0f;
    render_gradient_box(b, colours, 2, 0x0C000000);
    colours[0] = colours[2] = side.value;
    colours[1] = colours[3] = 0x08FFFFFF;
    b->y += 2.0f;
    b->x += rect->width;
    b->height -= 2.0f;
    b->z *= 1.05f;
    render_gradient_box(b, colours, 2, 0x84000000);
    colours[0] = 0x08FFFFFF;
    colours[3] = side.value;
    b->width = rect->width + 2.0f;
    b->height = 3.0f;
    b->y += rect->height;
    b->x -= rect->width;
    render_gradient_box(b, colours, 2, 0x84000000);
}

void cmdlist_build_button_glyphs(int player)
{
    int i;
    unsigned short *keys;
    unsigned short *key;
    register unsigned flag;
    unsigned pad;
    int j;
    unsigned short button;
    register unsigned int v261681;
    ButtonNames *names;
    pad = 0;
    names = &g_cmdlist_button_glyphs;

    if (g_system_port_types[input_get_player_port(player)] & 0x80) {
        pad = 1;
        keys = g_button_map_second[player];
        flag = 1;
        pad = 1;
        names->pad = flag;
    } else {
        keys = g_button_map[player];
        names->pad = 0;
    }
    for (i = 0; i < 4; i = i + 1) {
        key = keys;
        button = g_cmdlist_action_button_masks[i];
        v261681 = 47;
        names->glyph[i] = v261681;
        names->colour[i] = 0xFFE80000;
        names->shadow[i] = 0xFF400000;
        for (j = 0; 8 > j; j = 1 + j) {
            if (*key++ == button) {
                names->glyph[i] = g_cmdlist_button_letters[j];
                if (pad) {
                    names->colour[i] = 0xF0FFFFFF;
                    names->shadow[i] = 0xFF00D030;
                } else {
                    names->colour[i] = g_cmdlist_button_glyph_colors[j];
                    names->shadow[i] = g_cmdlist_button_shadow_colors[j];
                }
                j = 8;
            }
        }
    }
}

/* Draw formatted text: bottom-aligned after a measuring pass, with either
   fixed button art or the names set up by cmdlist_build_button_glyphs. A negative size
   draws the shadowed form. */
void cmdlist_draw_command_text(float x, float y, float size, int player, char *text, int only, char *fallback)
{
    int flip;
    char * keypad;
    char * keys;
    int seven;
    float start;
    int mode;
    int shadow;
    char *p;
    char *q;
    char *name;
    float width;
    float total;
    int n;
    int alpha;
    char c;
    int i;
    Font *font;

    keypad = g_cmdlist_direction_mirror_map;
    keys = g_cmdlist_direction_opposite_map;
    start = x;
    shadow = 0;
    mode = 0;
    flip = 0;
    seven = g_fighters_move_family[player].move_family == 7;

    if (player < 0)
        flip = 1;
    if (size < 0.0f) {
        shadow = 1;
        size = -size;
    }
    font = &g_text_layout;
    font->size = size;
    text_reset();
    text_printf(g_cmdlist_command_style_fmt);
    p = text;

    while (*p) {
        if (*p++ == '\n') {
            width = 0.0f;
            y -= 22.0f;
            q = p;
            while (*q) {
                switch (*q++) {
                case '1': case '2': case '3': case '4': case '6': case '7': case '8': case '9':
                case 'A': case 'B': case 'K': case 'G': case ',':
                    if (*q == '-') {
                        width += 40.0f;
                        q++;
                    } else
                        width += 20.0f;
                    break;
                case 'a': case 'b': case 'k': case 'g':
                    width += 15.0f;
                    break;
                case ' ':

                    width += 16.0f;
                    break;
                case '~':
                    width += 22.0f;
                    break;
                case '>':
                    width += 1.0f;
                    break;
                case '<':
                    width -= 1.0f;
                    break;
                case '+':
                    width += text_measure(g_cmdlist_plus_measure_fmt, 1.25f, 1.25f);
                    break;
                case '*':
                    width += 20.0f;
                    break;
                case '!':

                    break;
                case ':':
                colon:
                    width += text_measure(g_cmdlist_or_measure_fmt);
                    break;
                case '@':
                    n = text_parse_int(&q);
                    if (n == 1)
                        goto colon;
                    else if (n >= 64)
                        name = fallback;

                    else {
                        if (seven && n >= 44 && n <= 49)
                            n += 21;
                        name = g_cmdlist_condition_texts[n];
                    }
                    text_printf(g_cmdlist_word_measure_style);
                    width += text_measure(name) + 2.0f;
                    g_text_state.unk_04 = 0;
                    break;
                case '{': {
                    char buffer[256];
                    char *d;
                    d = buffer;

                    while (*q != '}')
                        *d++ = *q++;
                    *d = 0;
                    q++;
                    text_reset();
                    text_printf(g_cmdlist_buffer_measure_style);
                    width += text_measure(buffer);
                    g_text_state.unk_04 = 0;
                    break;
                    }
                }
            }
            total = width;
    if (0) /* SHC regalloc barrier */
        font->size = total;
        }
    }
    if (g_command_button_display == 0) {
        for (; *text; text++) {
            if (!shadow)
                g_text_state.alpha = 4;
            else {
                if (0) /* SHC regalloc barrier */
                    font->unk_00 = i;
                if (0)
                    font->unk_00 = i;
                font->unk_08 = 32;

                g_text_state.alpha = 0;
            }
            c = *text;
            if (g_cmdlist_player_side && c >= '0' && c <= '9') {
                if (!flip)
                    c = keypad[c - '0'];
                else
                    c = keys[c - '0'];
            }

            if (c >= 'a' && c <= 'z')
                mode = 3;
            else {

                if (c != '+')
                    mode = 0;
            }

            if (text[1] != '-') {

                switch (c) {
                case '\n':
                    x = start - total + 522.0f;
                    y += 22.0f;
                    break;
                case 'A':
                    x = text_draw_char(x + 0.0f, y + 12.0f, size, 1.0f, 1.0f, 'a', 0xE8E8E8E8, 0xFFE88800);
                    break;
                case 'B':
                    x = text_draw_char(x + 0.0f, y + 12.0f, size, 1.0f, 1.0f, 'b', 0xE8E8E8E8, 0xFF30E830);
                    break;
                case 'K':
                    x = text_draw_char(x + 0.0f, y + 12.0f, size, 1.0f, 1.0f, 'k', 0xE8E8E8E8, 0xFF30A8F8);
                    break;
                case 'G':
                    x = text_draw_char(x + 0.0f, y + 12.0f, size, 1.0f, 1.0f, 'g', 0xE8E8E8E8, 0xFFE82828);
                    break;
                case 'a':
                    x = text_draw_char(x + 0.0f, y + 15.0f, size, 0.75f, 0.75f, 'a', 0xE8E8E8E8, 0xFFE88800);
                    break;
                case 'b':
                    x = text_draw_char(x + 0.0f, y + 15.0f, size, 0.75f, 0.75f, 'b', 0xE8E8E8E8, 0xFF30E830);
                    break;
                case 'k':
                    x = text_draw_char(x + 0.0f, y + 15.0f, size, 0.75f, 0.75f, 'k', 0xE8E8E8E8, 0xFF30A8F8);
                    break;
                case 'g':
                    x = text_draw_char(x + 0.0f, y + 15.0f, size, 0.75f, 0.75f, 'g', 0xE8E8E8E8, 0xFFE82828);
                    break;
                case '1': case '2': case '3': case '4': case '6': case '7': case '8': case '9':

                    text_printf(g_cmdlist_direction_fmt, x, y, size, c - ' ');
                    x = g_text_state.x;
                    break;
                case ' ':

                    x += 16.0f;
                    break;
                case '~':
                    x += 21.0f;
                    break;
                case '>':
                    x += 1.0f;
                    break;
                case '<':
                    x -= 1.0f;
                    break;
                case '+':
                    text_printf(g_cmdlist_plus_fmt, x, y + mode, size, 1.25f, 1.25f);
                    x = g_text_state.x;
                    break;
                case '*':
                    text_printf(g_cmdlist_star_fmt, x, y, size);
                    x = g_text_state.x;
                    break;
                case ',':
                    text_printf(g_cmdlist_comma_fmt, x, y, size);
                    x = g_text_state.x;
                    break;
                case '!':

                    flip = !flip;
                    break;
                case ':':
                colon2:
                    text_set_scale(1.0f);
                    text_printf(g_cmdlist_or_fmt, x, y, size);
                    x = g_text_state.x;
                    break;
                case '@':
                    text++;

                    n = text_parse_int(&text);
                    text--;
                    if (n == 1)
                        goto colon2;
                    else if (n >= 64) {
                        name = fallback;

                        if (name == 0 || *name == 0) {
                            name = g_cmdlist_missing_text;
                        } else {
                        }
                    } else if (only < 0)
                        break;
                    else {

                        if (seven && n >= 44 && n <= 49)
                            n += 21;
                        name = g_cmdlist_condition_texts[n];
                    }
                    alpha = g_text_state.alpha;

                    text_printf(g_cmdlist_word_shadow_fmt, x + 0.63f, y + 3.63f, size * 0.98f, 0x90000000, name, 0xFFE8E8E8);
                    g_text_state.alpha = alpha;
                    text_printf(g_cmdlist_word_fmt, x, y + 3.0f, size, name);
                    x = g_text_state.x + 2.0f;
                    continue;

                case '{': {
                    char buffer[256];
                    char *d;
                    alpha = g_text_state.alpha;

                    d = buffer;

                    text++;

                    while (*text != '}')
                        *d++ = *text++;
                    *d = 0;
                    text_reset();
                    g_text_state.alpha = alpha;
                    text_printf(g_cmdlist_buffer_shadow_style, x + 0.63f, y + 1.63f, font->size * 0.98f, 0x90000000);
                    g_text_state.alpha = alpha;
                    text_printf(buffer);
                    g_text_state.alpha = alpha;
                    text_printf(g_cmdlist_buffer_style, x, y + 1.0f, font->size, 0xFFE8E8E8);
                    g_text_state.alpha = alpha;
                    text_printf(buffer);
                    g_text_state.unk_04 = 0;
                    x = g_text_state.x + 2.0f;
                    break;
                    }
                }
            } else {
                switch (text[0]) {
                case 'A':
                    x = text_draw_char(x + 0.0f, y + 12.0f, size, 2.0f, 1.0f, 'a', 0xE8C04848, 0xFFE88800);
                    break;
                case 'B':
                    x = text_draw_char(x + 0.0f, y + 12.0f, size, 2.0f, 1.0f, 'b', 0xE8188000, 0xFF30E830);
                    break;
                case 'K':
                    x = text_draw_char(x + 0.0f, y + 12.0f, size, 2.0f, 1.0f, 'k', 0xE82068C0, 0xFF30A8F8);
                    break;
                case 'G':
                    x = text_draw_char(x + 0.0f, y + 12.0f, size, 2.0f, 1.0f, 'g', 0xE8580024, 0xFFE82828);
                    break;
                case '1': case '2': case '3': case '4': case '6': case '7': case '8': case '9':

                    text_printf(g_cmdlist_direction_wide_fmt, x, y, size, 2.0f, 1.0f, 0xFFC87878, c - ' ', 0xFFE8E8E8);
                    x = g_text_state.x;
                    break;
                }
                text++;

            }
        }
    } else {
        unsigned int *edge;
        unsigned int *colour;
        char *glyph;

        glyph = g_cmdlist_button_glyphs.glyph;
        colour = g_cmdlist_button_glyphs.colour;
        edge = g_cmdlist_button_glyphs.shadow;
        for (; *text; text++) {
            if (!shadow)
                g_text_state.alpha = 4;
            else {
                font->unk_08 = 0;

                g_text_state.alpha = 0;
            }
            i = 0;

            c = *text;
            if (g_cmdlist_player_side && c >= '0' && c <= '9') {
                if (!flip)
                    c = keypad[c - '0'];
                else
                    c = keys[c - '0'];
            }
            if (c >= 'a' && c <= 'z')
                mode = 3;
            else if (c != '+')
                mode = 0;
            if (text[1] != '-') {
                switch (c) {
                case '\n':
                    x = start - total + 522.0f;
                    y += 22.0f;
                    break;
                case 'G':
                    i++;
                case 'K':
                    i++;
                case 'B':
                    i++;
                case 'A':
                    x = text_draw_char(x + 0.0f, y + 12.0f, size, 1.0f, 1.0f, glyph[i], colour[i], edge[i]);
                    break;
                case 'g':
                    i++;
                case 'k':
                    i++;
                case 'b':
                    i++;
                case 'a':
                    x = text_draw_char(x + 0.0f, y + 15.0f, size, 0.75f, 0.75f, glyph[i], colour[i], edge[i]);
                    break;
                case '1': case '2': case '3': case '4': case '6': case '7': case '8': case '9':
                    text_printf(g_cmdlist_direction_narrow_fmt, x, y, size, c - ' ');
                    x = g_text_state.x;
                    break;
                case ' ':

                    x += 16.0f;
                    break;
                case '~':
                    x += 21.0f;
                    break;
                case '>':
                    x += 1.0f;
                    break;
                case '<':
                    x -= 1.0f;
                    break;
                case '+':
                    text_printf(g_cmdlist_plus_fmt, x, y + mode, size, 1.25f, 1.25f);
                    x = g_text_state.x;
                    break;
                case '*':
                    text_printf(g_cmdlist_star_fmt, x, y, size);
                    x = g_text_state.x;
                    break;
                case ',':
                    text_printf(g_cmdlist_comma_fmt, x, y, size);
                    x = g_text_state.x;
                    break;
                case '!':

                    flip = !flip;
                    break;
                case ':':
                colon3:
                    text_set_scale(1.0f);
                    text_printf(g_cmdlist_or_fmt, x, y, size);
                    x = g_text_state.x;
                    break;
                case '@':
                    text++;
                    n = text_parse_int(&text);
                    text--;
                    if (n == 1)
                        goto colon3;
                    else if (n >= 64) {
                        name = fallback;
                        if (name == 0 || *name == 0) {
                            name = g_cmdlist_missing_text;
                        } else {
                        }
                    } else if (only < 0)
                        break;
                    else {

                        if (seven && n >= 44 && n <= 49)
                            n += 21;
                        name = g_cmdlist_condition_texts[n];
                    }
                    alpha = g_text_state.alpha;
                    text_printf(g_cmdlist_word_shadow_fmt, x + 0.63f, y + 3.63f, size * 0.98f, 0x90000000, name, 0xFFE8E8E8);
                    g_text_state.alpha = alpha;
                    text_printf(g_cmdlist_word_fmt, x, y + 3.0f, size, name);
                    x = g_text_state.x + 2.0f;
                    continue;

                case '{': {
                    char buffer[256];
                    char *d;
                    alpha = g_text_state.alpha;
                    d = buffer;
                    text++;
                    while (*text != '}')
                        *d++ = *text++;
                    *d = 0;
                    text_reset();
                    g_text_state.alpha = alpha;
                    text_printf(g_cmdlist_buffer_shadow_style, x + 0.63f, y + 1.63f, font->size * 0.98f, 0x90000000);
                    g_text_state.alpha = alpha;
                    text_printf(buffer);
                    g_text_state.alpha = alpha;
                    text_printf(g_cmdlist_buffer_style, x, y + 1.0f, font->size, 0xFFE8E8E8);
                    g_text_state.alpha = alpha;
                    text_printf(buffer);
                    g_text_state.unk_04 = 0;
                    x = g_text_state.x + 2.0f;
                    break;
                    }
                }
            } else {
                switch (c) {
                case 'G':
                    i++;
                case 'K':
                    i++;
                case 'B':
                    i++;
                case 'A':
                    x = text_draw_char(x + 0.0f, y + 12.0f, size, 2.0f, 1.0f, glyph[i], colour[i], edge[i]);
                    break;
                case '1': case '2': case '3': case '4': case '6': case '7': case '8': case '9':
                    text_printf(g_cmdlist_direction_wide_fmt, x, y, size, 2.0f, 1.0f, 0xFFC87878, c - ' ', 0xFFE8E8E8);
                    x = g_text_state.x;
                    break;
                }
                text++;
            }
        }
    }
    font->unk_08 = 0;
    text_printf(g_cmdlist_text_restore_style);
}
