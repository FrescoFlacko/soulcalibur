/* @unit 8c0fce60-8c0fd260 @fill nop:00 -round=zero -speed */
/* Help text bar: a flat box near the bottom of the screen with up to a few lines of text in it. */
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

void help_draw_background(float h)
{
    Box b;
    BoxColors c;

    c.a = c.b = c.c = c.d = g_help_state.color;
    b.x = 0.0f;
    b.y = g_help_state.y;
    b.z = g_help_state.z;
    b.w = 640.0f;
    b.h = h;
    {
        int mode = (g_help_state.flags & 1) ? 2 : 0;

        render_gradient_box(&b, (unsigned int *)&c, mode, 0);
    }
}

void help_init(void)
{
    HelpState *s = &g_help_state;
    int i;

    s->y = 350.0f;
    s->z = 2000.0f;
    s->color = 0x80000000;
    s->flags = 3;
    s->margin_y = 5.0f;
    s->margin_x = 127.999995f;
    s->line_count = i = 0;
    s->unk_28 = i;
    s->unk_2C = i;
    s->hidden = i;
    s->delay = 2;
    s->unk_34 = i;
    for (i = 0; i < 2; i++) {
        s->scale_x[i] = 1.0f;
        s->scale_y[i] = 1.0f;
    }
}

void help_count_lines(HelpText *p, int a, int n)
{
    HelpLine *q;

    if (p) {
        g_help_state.line_count = 0;
        for (q = p->side; q < &p->side[2]; q++) {
            if (q->text[n] != 0)
                g_help_state.line_count++;
        }
    }
}

void help_reset_delay(void)
{
    HelpState *s = &g_help_state;

    s->delay = 2;
    s->unk_34 = 0;
}

static int lang(void)
{
    int l = g_system_language - 1;

    if (l < 0 || l > 3)
        l = 0;
    return l;
}

void help_draw(HelpText *p, int a)
{
    TextState saved;
    float top;
    float sum;
    float lines;
    float text;
    float pad;
    float h;
    int n;
    int i;

    if (g_help_state.hidden)
        return;
    saved = g_text_state;
    if (p) {
        n = g_system_language - 1;
        if (n < 0 || n > 3)
            n = 0;
        help_count_lines(p, a, n);
    }
    lines = 0.0f;
    for (i = 0; i < g_help_state.line_count; i++)
        lines += g_help_state.scale_y[i];
    pad = g_help_state.margin_y * 2.0f;
    text = lines * 20.0f;
    if (g_help_state.flags & 2)
        h = pad + 40.0f;
    else
        h = text + pad;
    help_draw_background(h);
    if (!p)
        return;
    sum = 0.0f;
    text_printf(s_help_fmt_text_style, 7);
    text_printf(s_help_fmt_depth, g_help_state.z + 10.0f);
    top = g_help_state.y + h / 2.0f - text / 2.0f + 2.0f;
    for (i = 0; i < g_help_state.line_count; i++) {
        HelpLine *q = p->side + i;
        char *t = q->text[n];
        float w;
        float x;
        PrintColor color;
        float y;

        if (t == 0)
            continue;

        w = text_measure(t);
        text_printf(s_help_fmt_line_scale_xy, g_help_state.scale_x[i], g_help_state.scale_y[i]);
        y = top + 20.0f * sum;
        if (q->flags & 1)
            x = -g_help_state.margin_x - w + 640.0f;
        else if (q->flags & 2)
            x = g_help_state.margin_x;
        else
            x = 320.0f - w / 2.0f;
        color.word = q->color;
        color.b[3] = 255;
        text_set_color(color.word);
        text_set_position(math_floor(x), math_floor(y));
        text_printf(t);
        sum += g_help_state.scale_y[i];
    }
    g_text_state = saved;
}
