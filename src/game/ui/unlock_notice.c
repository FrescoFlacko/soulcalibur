/* @unit 8c0fd260-8c0fdf40 @fill nop:00 -round=zero -speed */
/* Message window: up to ten centred lines over a gradient panel, with an optional zooming picture. */
typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    char *text;
    float scale;
    unsigned int color;
    int center;
} WindowLine;

typedef struct {
    short unk_00;
    unsigned short pressed;
} Pad;

typedef struct {
    int base;
    short kind;
    short id;
    int tex;
    float w, h;
    float tw, th;
    unsigned int tsp, tcw;
    int frame;
    int voice;
    int rows;
    float y;
    float scale;
    float zoom;
    Pad *pad;
    int count;
    WindowLine line[10];
} Window;

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char unk_0C[0x1C - 0x0C];
    unsigned int addr;
    char unk_20[0x40 - 0x20];
} TexEntry;

typedef struct {
    float x, y;
    float w, h;
    float u, v;
    float du, dv;
    float z;
    unsigned int *color;
    unsigned int tsp, tcw;
} TaRect;

typedef struct {
    unsigned int c[4];
} Colors;

typedef struct {
    int unk_00[16];
} TextState;

typedef union {
    unsigned int w;
    unsigned char b[4];
} Color;

/* a string constant of this file, laid out with the image's data */
typedef struct {
    char s[4];
} Text;

#define TEX_ADDR(t) (((t)->addr >> 3 & 0x1FFFFF) | (t)->format)

extern Window *g_unlock_notice;
extern int g_system_language;
extern int g_system_tick;
extern int g_match_rule;
extern short g_scroll_plane;
extern TexEntry g_texture_table[];
extern TextState g_text_state;
extern char *g_unlock_notice_titles[];
extern char *g_unlock_feature_names[];
extern char *g_unlock_character_texts[];
extern char *g_unlock_stage_texts[];
extern char *g_unlock_enbu_texts_1[];
extern char *g_unlock_enbu_texts_2[];
extern char *g_unlock_enbu_texts_3[];
extern char *g_unlock_costume_texts_1[];
extern char *g_unlock_costume_texts_2[];
extern char *g_unlock_costume_texts_3[];
extern char *g_unlock_costume_texts_4[];
extern char *g_unlock_mode_texts[];
extern char *g_unlock_guide_texts[][2][4];
extern char *g_character_full_names[];
extern char *g_unlock_stage_names[];
extern int g_stage_preview_data[];
extern int g_stage_preview_size[];
extern const Colors g_unlock_notice_edge_colors;
extern const char s_unlock_notice_fmt_text_style[];
extern const char s_unlock_notice_fmt_depth[];
extern const char s_unlock_notice_fmt_line_scale[];
extern const char s_unlock_notice_fmt_title_style[];
extern const char s_unlock_notice_congratulations[];
extern const char s_unlock_notice_fmt_medium_font[];
extern const Text s_unlock_notice_fmt_color;
extern const char s_unlock_notice_fmt_subject[];
extern void replay_draw_exit_prompt(int n);
extern void fade_start(int kind, int time);
extern float math_sin_turns(float a);
extern void text_printf(const char *fmt, ...);
extern void text_set_color(unsigned int color);
extern void text_set_proportional(int n);
extern void text_set_position(float x, float y);
extern float text_measure(const char *text, ...);
extern void text_printf_centered(float x, float y, const char *fmt, ...);
extern void texture_set_human_page(int n);
extern int scroll_load_texture(int w, int h, int format, unsigned int flags, int p);
extern void scroll_draw(void);
extern void bgm_play(int n);
extern void bgm_stop(void);
extern void sound_play_announcer(int n);
extern void jpeg_decode(int a, int b, int c, int *out);
extern void render_rect_translucent_textured(TaRect *r);
extern void menu_draw_gradient_box(Box *b, float r, unsigned int *c, Colors *d);
extern void menu_init_checker_background(int x, int y, int bank, int arg);
extern void menu_draw_green_background(void);
extern int versus_screen_upload_portrait(int bank, int p, int d);
extern int versus_screen_load_portrait(int id, int d);

void unlock_notice_init(int kind, int id, Window *work, Pad *pad)
{
    int out[7];
    int unused[18];     /* the original reserves this space and never touches it */
    int n;
    int lang;
    unsigned int i;
    WindowLine *l;
    TexEntry *t;

    lang = g_system_language - 1;
    if (lang < 0 || lang > 4)
        lang = 0;
    g_unlock_notice = work;
    g_unlock_notice->kind = kind;
    g_unlock_notice->id = id;
    g_unlock_notice->base = (int)(work + 1) + 31 & ~31;
    g_unlock_notice->frame = 0;
    g_unlock_notice->voice = 59;
    g_unlock_notice->pad = pad;
    g_unlock_notice->rows = 0;
    g_unlock_notice->scale = 1.5f;
    g_unlock_notice->zoom = 1.0f;
    for (i = 0; i < 10; i++) {
        l = &g_unlock_notice->line[i];
        l->text = 0;
        l->scale = 1.0f;
        l->color = 0xFFFFFFFF;
        l->center = 1;
    }
    g_unlock_notice->count = 0;
    bgm_stop();
    fade_start(5, 10);
    menu_init_checker_background(1, 0, 26, 0x80909090);
    texture_set_human_page(0);
    g_scroll_plane = 152;
    switch (kind) {
    case 0:
        l = &g_unlock_notice->line[0];
        l->text = g_unlock_character_texts[lang];
        l->scale = 1.1f;
        l->color = 0xFFFFFFFF;
        l->center = 1;
        l = &g_unlock_notice->line[1];
        l->text = g_character_full_names[id];
        l->scale = 1.5f;
        l->color = 0xFFFFFF00;
        l->center = 1;
        g_unlock_notice->count = 2;
        g_unlock_notice->rows = 2;
        if (id != 21)
            versus_screen_load_portrait(id * 4 + 1, g_unlock_notice->base);
        else
            versus_screen_load_portrait(17, g_unlock_notice->base);
        g_unlock_notice->tex = versus_screen_upload_portrait(1, g_unlock_notice->base, 0x80000001);
        t = &g_texture_table[g_unlock_notice->tex];
        g_unlock_notice->w = 238.0f;
        g_unlock_notice->h = 220.0f;
        g_unlock_notice->tw = 256.0f;
        g_unlock_notice->th = 256.0f;
        g_unlock_notice->tsp = 0x94B020ED;
        g_unlock_notice->tcw = TEX_ADDR(t) | 0x4000000;
        g_unlock_notice->y = 220.0f;
        g_unlock_notice->zoom = 0.7f;
        g_unlock_notice->scale = 1.3f;
        g_unlock_notice->voice = 58;
        break;
    case 1:
        l = &g_unlock_notice->line[0];
        l->text = g_unlock_stage_texts[lang];
        l->scale = 1.0f;
        l->color = 0xFFFFFFFF;
        l->center = 1;
        l = &g_unlock_notice->line[1];
        l->text = g_unlock_stage_names[id];
        l->scale = 1.5f;
        l->color = 0xFFFFFF00;
        l->center = 1;
        g_unlock_notice->count = 2;
        g_unlock_notice->rows = 2;
        jpeg_decode(g_stage_preview_data[id], g_stage_preview_size[id], g_unlock_notice->base, out);
        n = scroll_load_texture(256, 128, 2307, 0x80000001, g_unlock_notice->base);
        g_unlock_notice->tex = (unsigned short)n;
        t = &g_texture_table[g_unlock_notice->tex];
        g_unlock_notice->w = 256.0f;
        g_unlock_notice->h = 96.0f;
        g_unlock_notice->tw = 256.0f;
        g_unlock_notice->th = 128.0f;
        g_unlock_notice->tsp = 0x94B020EC;
        g_unlock_notice->tcw = TEX_ADDR(t);
        g_unlock_notice->y = 200.0f;
        break;
    case 2:
        l = &g_unlock_notice->line[0];
        l->text = g_unlock_costume_texts_1[lang];
        l->scale = 1.1f;
        l->color = 0xFFFFFFFF;
        l->center = 1;
        l = &g_unlock_notice->line[1];
        l->text = g_unlock_costume_texts_2[lang];
        l->scale = 1.1f;
        l->color = 0xFFFFFFFF;
        l->center = 1;
        l = &g_unlock_notice->line[2];
        l->text = g_character_full_names[id];
        l->scale = 1.5f;
        l->color = 0xFFFFFF00;
        l->center = 1;
        l = &g_unlock_notice->line[3];
        l->text = g_unlock_costume_texts_3[lang];
        l->scale = 1.1f;
        l->color = 0xFFFFFFFF;
        l->center = 1;
        l = &g_unlock_notice->line[4];
        l->text = g_unlock_costume_texts_4[lang];
        l->scale = 1.1f;
        l->color = 0xFFFFFFFF;
        l->center = 1;
        g_unlock_notice->count = 5;
        g_unlock_notice->rows = 5;
        g_unlock_notice->scale = 1.0f;
        if (id != 21)
            versus_screen_load_portrait(id * 4 + 1, g_unlock_notice->base);
        else
            versus_screen_load_portrait(17, g_unlock_notice->base);
        g_unlock_notice->tex = versus_screen_upload_portrait(1, g_unlock_notice->base, 0x80000001);
        t = &g_texture_table[g_unlock_notice->tex];
        g_unlock_notice->w = 238.0f;
        g_unlock_notice->h = 220.0f;
        g_unlock_notice->tw = 256.0f;
        g_unlock_notice->th = 256.0f;
        g_unlock_notice->tsp = 0x94B020ED;
        g_unlock_notice->tcw = TEX_ADDR(t) | 0x4000000;
        g_unlock_notice->y = 190.0f;
        g_unlock_notice->zoom = 0.55f;
        break;
    case 3:
        break;
    case 4:
        l = &g_unlock_notice->line[0];
        l->text = g_unlock_enbu_texts_1[lang];
        l->scale = 1.1f;
        l->color = 0xFFFFFFFF;
        l->center = 1;
        l = &g_unlock_notice->line[1];
        l->text = g_unlock_enbu_texts_2[lang];
        l->scale = 1.1f;
        l->color = 0xFFFFFFFF;
        l->center = 1;
        l = &g_unlock_notice->line[2];
        l->text = g_unlock_enbu_texts_3[lang];
        l->scale = 1.1f;
        l->color = 0xFFFFFFFF;
        l->center = 1;
        l = &g_unlock_notice->line[3];
        l->text = g_character_full_names[id];
        l->scale = 1.5f;
        l->color = 0xFFFFFF00;
        l->center = 1;
        g_unlock_notice->count = 4;
        g_unlock_notice->rows = 4;
        g_unlock_notice->scale = 1.2f;
        if (id != 21)
            versus_screen_load_portrait(id * 4 + 1, g_unlock_notice->base);
        else
            versus_screen_load_portrait(17, g_unlock_notice->base);
        g_unlock_notice->tex = versus_screen_upload_portrait(1, g_unlock_notice->base, 0x80000001);
        t = &g_texture_table[g_unlock_notice->tex];
        g_unlock_notice->w = 238.0f;
        g_unlock_notice->h = 220.0f;
        g_unlock_notice->tw = 256.0f;
        g_unlock_notice->th = 256.0f;
        g_unlock_notice->tsp = 0x94B020ED;
        g_unlock_notice->tcw = TEX_ADDR(t) | 0x4000000;
        g_unlock_notice->y = 195.0f;
        g_unlock_notice->zoom = 0.55f;
        break;
    case 5:
        if (id < 4) {
            l = &g_unlock_notice->line[0];
            l->text = g_unlock_mode_texts[lang];
            l->scale = 1.1f;
            l->color = 0xFFFFFFFF;
            l = &g_unlock_notice->line[1];
            l->text = g_unlock_feature_names[id];
            l->scale = 1.3f;
            l->color = 0xFFFFFF00;
            g_unlock_notice->count = 2;
            g_unlock_notice->rows = 2;
        } else {
            g_unlock_notice->count = 4;
            g_unlock_notice->rows = 4;
            for (i = 0; i < 4; i++) {
                l = &g_unlock_notice->line[i];
                l->text = g_unlock_guide_texts[lang][id - 4][i];
                l->scale = 1.1f;
                l->color = 0xFFFFFFFF;
            }
        }
        g_unlock_notice->scale = 1.2f;
        break;
    }
    bgm_play(48);
}

int unlock_notice_update(void)
{
    TextState saved;
    Pad *pad;
    float h;
    float y;
    int i;

    saved = g_text_state;
    if (g_unlock_notice->frame == 90)
        sound_play_announcer(g_unlock_notice->voice);
    h = g_unlock_notice->scale * g_unlock_notice->rows * 26.0f + 20.0f;
    if (g_unlock_notice->kind == 5)
        y = 280.0f - h / 2.0f;
    else
        y = 410.0f - h;
    {
        unsigned int c[9];
        Box b;
        Colors edge;
        Color glow;

        edge = g_unlock_notice_edge_colors;
        glow.w = 0xE03030E0;
        glow.b[3] = math_sin_turns(g_system_tick / 60.0f) * 80.0f + 160.0f;
        c[8] = glow.w;
        c[4] = c[5] = c[6] = c[7] = 0x20000080;
        c[1] = 0xFFE0E0E0;
        c[3] = 0xFFD0D0D0;
        c[0] = c[2] = 0xFF808080;
        b.x = 50.0f;
        b.y = y;
        b.w = 540.0f;
        b.h = h;
        b.z = 5.0f;
        menu_draw_gradient_box(&b, 12.0f, c, &edge);
    }
    text_printf(s_unlock_notice_fmt_text_style, 7);
    text_printf(s_unlock_notice_fmt_depth, 100.0f);
    for (i = 0; i < g_unlock_notice->count; i++) {
        WindowLine *l = &g_unlock_notice->line[i];

        text_printf(s_unlock_notice_fmt_line_scale, l->scale);
        text_set_color(l->color);
        if (l->center) {
            float w = text_measure(l->text);

            text_set_position(320.0f - w / 2.0f, y + (g_unlock_notice->scale * 20.0f + 6.0f) * i + 15.0f);
        } else {
            text_set_position(60.0f, y + (g_unlock_notice->scale * 20.0f + 6.0f) * i + 15.0f);
        }
        text_printf(l->text);
    }
    scroll_draw();
    menu_draw_green_background();
    text_set_proportional(1);
    text_printf(s_unlock_notice_fmt_title_style, 255, 10.0f, 10);
    text_printf_centered(320.0f, 50.0f, s_unlock_notice_congratulations);
    text_set_proportional(0);
    text_printf(s_unlock_notice_fmt_medium_font);
    if (g_system_tick % 8 / 4)
        text_printf(s_unlock_notice_fmt_color.s, 4);
    else
        text_printf(s_unlock_notice_fmt_color.s, 6);
    text_printf_centered(320.0f, 100.0f, s_unlock_notice_fmt_subject, g_unlock_notice_titles[g_unlock_notice->kind]);
    text_set_position(0.0f, 240.0f);
    {
        TaRect r;
        unsigned int c[4];
        int n;
        float s;

        c[0] = c[1] = c[2] = c[3] = 0xFFFFFFFF;
        switch (g_unlock_notice->kind) {
        case 0:
        case 1:
        case 2:
        case 4:
            if (g_unlock_notice->frame > 30)
                n = 30;
            else
                n = g_unlock_notice->frame;
            s = 100.0f - n / 30.0f * (100.0f - g_unlock_notice->zoom);
            r.u = 0.0f;
            r.v = 0.0f;
            r.du = g_unlock_notice->w / g_unlock_notice->tw;
            r.dv = g_unlock_notice->h / g_unlock_notice->th;
            r.w = g_unlock_notice->w * s;
            r.h = g_unlock_notice->h * s;
            r.x = 320.0f - r.w / 2.0f;
            r.y = g_unlock_notice->y - r.h / 2.0f;
            r.z = 200.0f;
            r.color = c;
            r.tsp = g_unlock_notice->tsp;
            r.tcw = g_unlock_notice->tcw;
            render_rect_translucent_textured(&r);
            break;
        }
    }
    g_text_state = saved;
    pad = g_unlock_notice->pad;
    if (g_unlock_notice->frame > 300) {
        replay_draw_exit_prompt(g_match_rule);
        if (pad->pressed & 0x8000) {
            bgm_stop();
            return 1;
        }
    }
    g_unlock_notice->frame++;
    return 0;
}
