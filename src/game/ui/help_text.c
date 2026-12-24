/* @unit 8c0fce60-8c0fd260 @fill nop:00 -round=zero -speed */
/* Help text bar: a flat box near the bottom of the screen with up to a few lines of text in it. */
#include "game/sc_ui_defs.h"
typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    float y;
    float z;
    unsigned int color;
    int flags;
    float margin_y;
    float margin_x;
    float scale_x[2];
    float scale_y[2];
    int unk_28;
    int unk_2C;
    short line_count;
    short delay;
    short unk_34;
    short hidden;
} HelpState;

typedef struct {
    char *text[4];
    unsigned int color;
    unsigned short flags;
    unsigned short unk_16;
} HelpLine;

typedef struct {
    HelpLine side[2];
} HelpText;

typedef struct {
    unsigned int a, b, c, d;
} BoxColors;

typedef struct {
    int unk_00[16];
} TextState;

typedef union {
    unsigned int word;
    unsigned char b[4];
} PrintColor;

extern HelpState g_help_state;
extern TextState g_text_state;
extern int g_system_language;
extern char s_help_fmt_text_style[];
extern char s_help_fmt_depth[];
extern char s_help_fmt_line_scale_xy[];
extern void render_gradient_box(Box *box, unsigned int *color, int a, int b);
extern float math_floor(float v);
extern void text_printf(char *fmt, ...);
extern void text_set_color(unsigned int color);
extern void text_set_position(float x, float y);
extern float text_measure(char *text, ...);

void help_draw_background(float height)
{
    Box box;
    BoxColors box_colors;

    box_colors.a = box_colors.b = box_colors.c = box_colors.d = g_help_state.color;
    box.x = 0.0f;
    box.y = g_help_state.y;
    box.z = g_help_state.z;
    box.w = SC_SCREEN_WIDTH_F;
    box.h = height;
    {
        int mode = (g_help_state.flags & 1) ? 2 : 0;

        render_gradient_box(&box, (unsigned int *)&box_colors, mode, 0);
    }
}

void help_init(void)
{
    HelpState *help_state = &g_help_state;
    int i;

    help_state->y = 350.0f;
    help_state->z = 2000.0f;
    help_state->color = 0x80000000;
    help_state->flags = 3;
    help_state->margin_y = 5.0f;
    help_state->margin_x = 127.999995f;
    help_state->line_count = i = 0;
    help_state->unk_28 = i;
    help_state->unk_2C = i;
    help_state->hidden = i;
    help_state->delay = 2;
    help_state->unk_34 = i;
    for (i = 0; i < 2; i++) {
        help_state->scale_x[i] = 1.0f;
        help_state->scale_y[i] = 1.0f;
    }
}

void help_count_lines(HelpText *help_text, int first, int language)
{
    HelpLine *help_line;

    if (help_text) {
        g_help_state.line_count = 0;
        for (help_line = help_text->side; help_line < &help_text->side[2]; help_line++) {
            if (help_line->text[language] != 0)
                g_help_state.line_count++;
        }
    }
}

void help_reset_delay(void)
{
    HelpState *help_state = &g_help_state;

    help_state->delay = 2;
    help_state->unk_34 = 0;
}

static int lang(void)
{
    int language = g_system_language - 1;

    if (language < 0 || language > 3)
        language = 0;
    return language;
}

/* Draws the help bar with the lines of p. Without p only the empty bar is drawn. The text is laid out with the
 * bar's own margins and line scales, and the caller's text state is put back afterwards. */
void help_draw(HelpText *help, int first)
{
    TextState saved;
    float top;
    float lines_above;
    float lines;
    float text_height;
    float padding;
    float height;
    int lang;
    int i;

    if (g_help_state.hidden)
        return;
    saved = g_text_state;
    if (help) {
        lang = g_system_language - 1;
        if (lang < 0 || lang > 3)
            lang = 0;
        help_count_lines(help, first, lang);
    }
    /* The bar is two lines high, or as high as its text. */
    lines = 0.0f;
    for (i = 0; i < g_help_state.line_count; i++)
        lines += g_help_state.scale_y[i];
    padding = g_help_state.margin_y * 2.0f;
    text_height = lines * 20.0f;
    if (g_help_state.flags & 2)
        height = padding + 40.0f;
    else
        height = text_height + padding;
    help_draw_background(height);
    if (!help)
        return;
    /* One line after the other: flush right, flush left or centred. */
    lines_above = 0.0f;
    text_printf(s_help_fmt_text_style, 7);
    text_printf(s_help_fmt_depth, g_help_state.z + 10.0f);
    top = g_help_state.y + height / 2.0f - text_height / 2.0f + 2.0f;
    for (i = 0; i < g_help_state.line_count; i++) {
        HelpLine *line = help->side + i;
        char *text = line->text[lang];
        float width;
        float x;
        PrintColor color;
        float y;

        if (text == 0)
            continue;

        width = text_measure(text);
        text_printf(s_help_fmt_line_scale_xy, g_help_state.scale_x[i], g_help_state.scale_y[i]);
        y = top + 20.0f * lines_above;
        if (line->flags & 1)
            x = -g_help_state.margin_x - width + SC_SCREEN_WIDTH_F;
        else if (line->flags & 2)
            x = g_help_state.margin_x;
        else
            x = SC_SCREEN_CENTER_X - width / 2.0f;
        color.word = line->color;
        color.b[3] = 255;
        text_set_color(color.word);
        text_set_position(math_floor(x), math_floor(y));
        text_printf(text);
        lines_above += g_help_state.scale_y[i];
    }
    g_text_state = saved;
}
