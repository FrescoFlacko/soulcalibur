/* @unit 8c0a1da0-8c0a30a0 -round=zero -speed */
/* Move list: the panel of the chosen move, and command text with pictures of the buttons. */
#include "game/sc_ui_defs.h"

#define EDGE_COLOR 0xFFD8D8D8
#define EDGE_COLOR_CLEAR 0x08FFFFFF
#define EDGE_SIZE 3.0f
#define DEPTH_STEP 1.05f /* each layer stands a little nearer */
#define TEXT_RIGHT 522.0f
#define TEXT_DROP 22.0f
#define GLYPH_DROP 12.0f
#define SMALL_GLYPH_DROP 15.0f
#define SMALL_GLYPH_SCALE 0.75f
#define BUTTON_COLOR 0xE8E8E8E8
#define A_EDGE_COLOR 0xFFE88800
#define B_EDGE_COLOR 0xFF30E830
#define K_EDGE_COLOR 0xFF30A8F8
#define G_EDGE_COLOR 0xFFE82828
#define SHADOW_COLOR 0x90000000
#define SHADOW_X 0.63f
#define SHADOW_DEPTH 0.98f
#define DIRECTION_COLOR 0xFFC87878
#define PLUS_SCALE 1.25f
#define BUTTON_WIDE 2.0f
#define PLUS_WIDTH 16.0f
#define DIRECTION_WIDTH 21.0f

typedef struct {
    float x, y, width, height, z;
} Band;
typedef union {
    unsigned int value;
    struct {
        unsigned char blue, green, red, alpha;
    } part;
} Colour;

typedef struct {
    int pad; /* 1 when the names are a joystick's */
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
    float x, y, z; /* 0x0C */
} Print;
typedef struct {
    int unk_00, unk_04, unk_08;
    float size;
} Font;
typedef struct {
    char unk_0000[23876];
    int unk_5D44;
    char unk_5D48[0x86DC - 23880];
} Body;

extern Print g_text_state;
extern Font g_text_layout;
extern int g_command_button_display;
extern struct {
    int move_family;
    char unk_04[0x86DC - 4];
} g_fighters_move_family[];
extern short g_cmdlist_player_side;
extern char *g_cmdlist_condition_texts[], *g_cmdlist_missing_text;
extern char g_cmdlist_direction_mirror_map[], g_cmdlist_direction_opposite_map[],
    g_cmdlist_command_style_fmt[], g_cmdlist_plus_measure_fmt[], g_cmdlist_or_measure_fmt[],
    g_cmdlist_word_measure_style[], g_cmdlist_buffer_measure_style[], g_cmdlist_direction_fmt[],
    g_cmdlist_plus_fmt[], g_cmdlist_star_fmt[], g_cmdlist_comma_fmt[], g_cmdlist_or_fmt[],
    g_cmdlist_word_shadow_fmt[], g_cmdlist_word_fmt[], g_cmdlist_buffer_shadow_style[],
    g_cmdlist_buffer_style[], g_cmdlist_direction_wide_fmt[], g_cmdlist_direction_narrow_fmt[],
    g_cmdlist_text_restore_style[];
extern int text_parse_int(char **text);
extern void text_printf(char *format, ...);
extern void text_reset(void);
extern void text_set_scale(float scale);
extern float text_measure(char *format, ...);
extern float text_draw_char(float x, float y, float z, float sx, float sy, char ch, unsigned color,
                            unsigned back);

void cmdlist_draw_panel(Band *rect, unsigned int colour, unsigned int edge)
{
    Colour top, side;
    Band band;
    unsigned int colours[4];
    Band *draw_band = &band;

    top.value = colour;
    side.value = edge;
    colours[0] = colours[1] = colours[2] = colours[3] = top.value;
    *draw_band = *rect;
    render_gradient_box(draw_band, colours, SC_LIST_TRANSLUCENT, SC_BLEND_SHADE);
    draw_band->z *= DEPTH_STEP;
    top.part.red >>= 1;
    top.part.green >>= 1;
    top.part.blue >>= 1;
    colours[0] = colours[1] = top.value;
    colours[2] = colours[3] = EDGE_COLOR;
    draw_band->height = EDGE_SIZE;
    draw_band->y -= EDGE_SIZE;
    render_gradient_box(draw_band, colours, SC_LIST_TRANSLUCENT, SC_BLEND_SHADE);
    colours[1] = colours[3] = EDGE_COLOR;
    draw_band->width = 2.0f;
    draw_band->height = rect->height + 3.5f;
    draw_band->x -= 2.0f;
    render_gradient_box(draw_band, colours, SC_LIST_TRANSLUCENT, SC_BLEND_SHADE);
    colours[0] = colours[2] = side.value;
    colours[1] = colours[3] = EDGE_COLOR_CLEAR;
    draw_band->y += 2.0f;
    draw_band->x += rect->width;
    draw_band->height -= 2.0f;
    draw_band->z *= DEPTH_STEP;
    render_gradient_box(draw_band, colours, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
    colours[0] = EDGE_COLOR_CLEAR;
    colours[3] = side.value;
    draw_band->width = rect->width + 2.0f;
    draw_band->height = EDGE_SIZE;
    draw_band->y += rect->height;
    draw_band->x -= rect->width;
    render_gradient_box(draw_band, colours, SC_LIST_TRANSLUCENT, SC_BLEND_ADD);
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
    register unsigned int blank_glyph;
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
        blank_glyph = 47;
        names->glyph[i] = blank_glyph;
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
void cmdlist_draw_command_text(float x, float y, float size, int player, char *text, int only,
                               char *fallback)
{
    int flip;
    char *keypad;
    char *keys;
    int seven;
    float start;
    int mode;
    int shadow;
    char *at;
    char *ahead;
    char *name;
    float width;
    float total;
    int line_number;
    int alpha;
    char letter;
    int i;
    Font *font;

    keypad = g_cmdlist_direction_mirror_map;
    keys = g_cmdlist_direction_opposite_map;
    start = x;
    shadow = 0;
    mode = 0;
    flip = 0;
    /* A negative player starts with directions flipped; a negative size draws a shadow pass. */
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
    at = text;

    /* Measure the last line first, so that it can be right-aligned. */
    while (*at) {
        if (*at++ == '\n') {
            width = 0.0f;
            y -= TEXT_DROP;
            ahead = at;
            while (*ahead) {
                switch (*ahead++) {
                case '1':
                case '2':
                case '3':
                case '4':
                case '6':
                case '7':
                case '8':
                case '9':
                case 'A':
                case 'B':
                case 'K':
                case 'G':
                case ',':
                    if (*ahead == '-') {
                        width += 40.0f;
                        ahead++;
                    } else
                        width += 20.0f;
                    break;
                case 'a':
                case 'b':
                case 'k':
                case 'g':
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
                    width += text_measure(g_cmdlist_plus_measure_fmt, PLUS_SCALE, PLUS_SCALE);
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
                    line_number = text_parse_int(&ahead);
                    if (line_number == 1)
                        goto colon;
                    else if (line_number >= 64)
                        name = fallback;

                    else {
                        if (seven && line_number >= 44 && line_number <= 49)
                            line_number += 21;
                        name = g_cmdlist_condition_texts[line_number];
                    }
                    text_printf(g_cmdlist_word_measure_style);
                    width += text_measure(name) + 2.0f;
                    g_text_state.unk_04 = 0;
                    break;
                case '{': {
                    char buffer[256];
                    char *out;
                    out = buffer;

                    while (*ahead != '}')
                        *out++ = *ahead++;
                    *out = 0;
                    ahead++;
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
    /* Buttons shown as the letters A, B, K and G in fixed colours. */
    if (g_command_button_display == 0) {
        for (; *text; text++) {
            if (!shadow)
                g_text_state.alpha = 4;
            else {
                if (0) /* SHC regalloc barrier */
                    font->unk_00 = i;
                if (0) /* SHC regalloc barrier */
                    font->unk_00 = i;
                font->unk_08 = 32;

                g_text_state.alpha = 0;
            }
            letter = *text;
            /* Turn the direction round for the side the player stands on. */
            if (g_cmdlist_player_side && letter >= '0' && letter <= '9') {
                if (!flip)
                    letter = keypad[letter - '0'];
                else
                    letter = keys[letter - '0'];
            }

            /* A plus sign after a small button is drawn three pixels lower. */
            if (letter >= 'a' && letter <= 'z')
                mode = 3;
            else {

                if (letter != '+')
                    mode = 0;
            }

            /* A dash after the symbol draws the button or direction wide. */
            if (text[1] != '-') {

                switch (letter) {
                case '\n':
                    x = start - total + TEXT_RIGHT;
                    y += TEXT_DROP;
                    break;
                case 'A':
                    x = text_draw_char(x + 0.0f, y + GLYPH_DROP, size, 1.0f, 1.0f, 'a',
                                       BUTTON_COLOR, A_EDGE_COLOR);
                    break;
                case 'B':
                    x = text_draw_char(x + 0.0f, y + GLYPH_DROP, size, 1.0f, 1.0f, 'b',
                                       BUTTON_COLOR, B_EDGE_COLOR);
                    break;
                case 'K':
                    x = text_draw_char(x + 0.0f, y + GLYPH_DROP, size, 1.0f, 1.0f, 'k',
                                       BUTTON_COLOR, K_EDGE_COLOR);
                    break;
                case 'G':
                    x = text_draw_char(x + 0.0f, y + GLYPH_DROP, size, 1.0f, 1.0f, 'g',
                                       BUTTON_COLOR, G_EDGE_COLOR);
                    break;
                case 'a':
                    x = text_draw_char(x + 0.0f, y + SMALL_GLYPH_DROP, size, SMALL_GLYPH_SCALE,
                                       SMALL_GLYPH_SCALE, 'a', BUTTON_COLOR, A_EDGE_COLOR);
                    break;
                case 'b':
                    x = text_draw_char(x + 0.0f, y + SMALL_GLYPH_DROP, size, SMALL_GLYPH_SCALE,
                                       SMALL_GLYPH_SCALE, 'b', BUTTON_COLOR, B_EDGE_COLOR);
                    break;
                case 'k':
                    x = text_draw_char(x + 0.0f, y + SMALL_GLYPH_DROP, size, SMALL_GLYPH_SCALE,
                                       SMALL_GLYPH_SCALE, 'k', BUTTON_COLOR, K_EDGE_COLOR);
                    break;
                case 'g':
                    x = text_draw_char(x + 0.0f, y + SMALL_GLYPH_DROP, size, SMALL_GLYPH_SCALE,
                                       SMALL_GLYPH_SCALE, 'g', BUTTON_COLOR, G_EDGE_COLOR);
                    break;
                case '1':
                case '2':
                case '3':
                case '4':
                case '6':
                case '7':
                case '8':
                case '9':

                    text_printf(g_cmdlist_direction_fmt, x, y, size, letter - ' ');
                    x = g_text_state.x;
                    break;
                case ' ':

                    x += PLUS_WIDTH;
                    break;
                case '~':
                    x += DIRECTION_WIDTH;
                    break;
                case '>':
                    x += 1.0f;
                    break;
                case '<':
                    x -= 1.0f;
                    break;
                case '+':
                    text_printf(g_cmdlist_plus_fmt, x, y + mode, size, PLUS_SCALE, PLUS_SCALE);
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

                    line_number = text_parse_int(&text);
                    text--;
                    if (line_number == 1)
                        goto colon2;
                    else if (line_number >= 64) {
                        name = fallback;

                        if (name == 0 || *name == 0) {
                            name = g_cmdlist_missing_text;
                        } else {
                        }
                    } else if (only < 0)
                        break;
                    else {

                        if (seven && line_number >= 44 && line_number <= 49)
                            line_number += 21;
                        name = g_cmdlist_condition_texts[line_number];
                    }
                    alpha = g_text_state.alpha;

                    text_printf(g_cmdlist_word_shadow_fmt, x + SHADOW_X, y + 3.63f,
                                size * SHADOW_DEPTH, SHADOW_COLOR, name, SC_COLOR_WHITE);
                    g_text_state.alpha = alpha;
                    text_printf(g_cmdlist_word_fmt, x, y + 3.0f, size, name);
                    x = g_text_state.x + 2.0f;
                    continue;

                case '{': {
                    char buffer[256];
                    char *out;
                    alpha = g_text_state.alpha;

                    out = buffer;

                    text++;

                    while (*text != '}')
                        *out++ = *text++;
                    *out = 0;
                    text_reset();
                    g_text_state.alpha = alpha;
                    text_printf(g_cmdlist_buffer_shadow_style, x + SHADOW_X, y + 1.63f,
                                font->size * SHADOW_DEPTH, SHADOW_COLOR);
                    g_text_state.alpha = alpha;
                    text_printf(buffer);
                    g_text_state.alpha = alpha;
                    text_printf(g_cmdlist_buffer_style, x, y + 1.0f, font->size, SC_COLOR_WHITE);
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
                    x = text_draw_char(x + 0.0f, y + GLYPH_DROP, size, BUTTON_WIDE, 1.0f, 'a',
                                       0xE8C04848, A_EDGE_COLOR);
                    break;
                case 'B':
                    x = text_draw_char(x + 0.0f, y + GLYPH_DROP, size, BUTTON_WIDE, 1.0f, 'b',
                                       0xE8188000, B_EDGE_COLOR);
                    break;
                case 'K':
                    x = text_draw_char(x + 0.0f, y + GLYPH_DROP, size, BUTTON_WIDE, 1.0f, 'k',
                                       0xE82068C0, K_EDGE_COLOR);
                    break;
                case 'G':
                    x = text_draw_char(x + 0.0f, y + GLYPH_DROP, size, BUTTON_WIDE, 1.0f, 'g',
                                       0xE8580024, G_EDGE_COLOR);
                    break;
                case '1':
                case '2':
                case '3':
                case '4':
                case '6':
                case '7':
                case '8':
                case '9':

                    text_printf(g_cmdlist_direction_wide_fmt, x, y, size, BUTTON_WIDE, 1.0f,
                                DIRECTION_COLOR, letter - ' ', SC_COLOR_WHITE);
                    x = g_text_state.x;
                    break;
                }
                text++;
            }
        }
    } else {
        /* Buttons shown with the player's own glyphs and colours; same symbols as above. */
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

            letter = *text;
            if (g_cmdlist_player_side && letter >= '0' && letter <= '9') {
                if (!flip)
                    letter = keypad[letter - '0'];
                else
                    letter = keys[letter - '0'];
            }
            if (letter >= 'a' && letter <= 'z')
                mode = 3;
            else if (letter != '+')
                mode = 0;
            if (text[1] != '-') {
                switch (letter) {
                case '\n':
                    x = start - total + TEXT_RIGHT;
                    y += TEXT_DROP;
                    break;
                case 'G':
                    i++;
                case 'K':
                    i++;
                case 'B':
                    i++;
                case 'A':
                    x = text_draw_char(x + 0.0f, y + GLYPH_DROP, size, 1.0f, 1.0f, glyph[i],
                                       colour[i], edge[i]);
                    break;
                case 'g':
                    i++;
                case 'k':
                    i++;
                case 'b':
                    i++;
                case 'a':
                    x = text_draw_char(x + 0.0f, y + SMALL_GLYPH_DROP, size, SMALL_GLYPH_SCALE,
                                       SMALL_GLYPH_SCALE, glyph[i], colour[i], edge[i]);
                    break;
                case '1':
                case '2':
                case '3':
                case '4':
                case '6':
                case '7':
                case '8':
                case '9':
                    text_printf(g_cmdlist_direction_narrow_fmt, x, y, size, letter - ' ');
                    x = g_text_state.x;
                    break;
                case ' ':

                    x += PLUS_WIDTH;
                    break;
                case '~':
                    x += DIRECTION_WIDTH;
                    break;
                case '>':
                    x += 1.0f;
                    break;
                case '<':
                    x -= 1.0f;
                    break;
                case '+':
                    text_printf(g_cmdlist_plus_fmt, x, y + mode, size, PLUS_SCALE, PLUS_SCALE);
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
                    line_number = text_parse_int(&text);
                    text--;
                    if (line_number == 1)
                        goto colon3;
                    else if (line_number >= 64) {
                        name = fallback;
                        if (name == 0 || *name == 0) {
                            name = g_cmdlist_missing_text;
                        } else {
                        }
                    } else if (only < 0)
                        break;
                    else {

                        if (seven && line_number >= 44 && line_number <= 49)
                            line_number += 21;
                        name = g_cmdlist_condition_texts[line_number];
                    }
                    alpha = g_text_state.alpha;
                    text_printf(g_cmdlist_word_shadow_fmt, x + SHADOW_X, y + 3.63f,
                                size * SHADOW_DEPTH, SHADOW_COLOR, name, SC_COLOR_WHITE);
                    g_text_state.alpha = alpha;
                    text_printf(g_cmdlist_word_fmt, x, y + 3.0f, size, name);
                    x = g_text_state.x + 2.0f;
                    continue;

                case '{': {
                    char buffer[256];
                    char *out;
                    alpha = g_text_state.alpha;
                    out = buffer;
                    text++;
                    while (*text != '}')
                        *out++ = *text++;
                    *out = 0;
                    text_reset();
                    g_text_state.alpha = alpha;
                    text_printf(g_cmdlist_buffer_shadow_style, x + SHADOW_X, y + 1.63f,
                                font->size * SHADOW_DEPTH, SHADOW_COLOR);
                    g_text_state.alpha = alpha;
                    text_printf(buffer);
                    g_text_state.alpha = alpha;
                    text_printf(g_cmdlist_buffer_style, x, y + 1.0f, font->size, SC_COLOR_WHITE);
                    g_text_state.alpha = alpha;
                    text_printf(buffer);
                    g_text_state.unk_04 = 0;
                    x = g_text_state.x + 2.0f;
                    break;
                }
                }
            } else {
                switch (letter) {
                case 'G':
                    i++;
                case 'K':
                    i++;
                case 'B':
                    i++;
                case 'A':
                    x = text_draw_char(x + 0.0f, y + GLYPH_DROP, size, BUTTON_WIDE, 1.0f, glyph[i],
                                       colour[i], edge[i]);
                    break;
                case '1':
                case '2':
                case '3':
                case '4':
                case '6':
                case '7':
                case '8':
                case '9':
                    text_printf(g_cmdlist_direction_wide_fmt, x, y, size, BUTTON_WIDE, 1.0f,
                                DIRECTION_COLOR, letter - ' ', SC_COLOR_WHITE);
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
