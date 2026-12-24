/* @unit 8c0fd260-8c0fdf40 @fill nop:00 -round=zero -speed */
/* Message window: up to ten centred lines over a gradient panel, with an optional zooming picture. */
#include "game/sc_ui_defs.h"

#define NOTICE_VOICE 59
#define CHARACTER_VOICE 58
#define VOICE_FRAME 90 /* when the announcer speaks */
#define PICTURE_ZOOM_FRAMES 30
#define NOTICE_FRAMES 300
#define FADE_FRAMES 10
#define TEXT_COLOR 0xFFFFFFFF
#define NAME_COLOR 0xFFFFFF00 /* what was unlocked */
#define TEXT_SCALE 1.1f
#define NAME_SCALE 1.5f
#define PORTRAIT_WIDTH 238.0f
#define PORTRAIT_HEIGHT 220.0f
#define PORTRAIT_TEXTURE_SIZE 256.0f
#define PORTRAIT_TSP 0x94B020ED
#define STAGE_WIDTH 256.0f
#define STAGE_HEIGHT 96.0f
#define STAGE_TSP 0x94B020EC
#define DEFAULT_PORTRAIT 17 /* shown when no character belongs to the notice */
#define LINE_HEIGHT 20.0f
#define LINE_GAP 6.0f
#define FIRST_GUIDE_NOTICE 4 /* notices from here on only show guide texts */
#define LAST_LANGUAGE 4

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

/* Sets up the notice about something new: kind is one of SC_UNLOCK_*, id the character, stage or feature. Fills in
 * the lines of text and loads the picture, behind the work area. */
void unlock_notice_init(int kind, int id, Window *work, Pad *pad)
{
    int out[7];
    int unused[18]; /* the original reserves this space and never touches it */
    int texture_id;
    int lang;
    unsigned int i;
    WindowLine *line;
    TexEntry *texture;

    lang = g_system_language - 1;
    if (lang < 0 || lang > LAST_LANGUAGE)
        lang = 0;
    g_unlock_notice = work;
    g_unlock_notice->kind = kind;
    g_unlock_notice->id = id;
    g_unlock_notice->base = (int)(work + 1) + SC_ALIGN_32 & ~SC_ALIGN_32;
    g_unlock_notice->frame = 0;
    g_unlock_notice->voice = NOTICE_VOICE;
    g_unlock_notice->pad = pad;
    g_unlock_notice->rows = 0;
    g_unlock_notice->scale = 1.5f;
    g_unlock_notice->zoom = 1.0f;
    for (i = 0; i < 10; i++) {
        line = &g_unlock_notice->line[i];
        line->text = 0;
        line->scale = 1.0f;
        line->color = TEXT_COLOR;
        line->center = 1;
    }
    g_unlock_notice->count = 0;
    bgm_stop();
    fade_start(SC_FADE_FROM_BLACK, FADE_FRAMES);
    menu_init_checker_background(1, 0, 26, 0x80909090);
    texture_set_human_page(0);
    g_scroll_plane = 152;
    switch (kind) {
    /* The large portrait of the character. */
    case SC_UNLOCK_CHARACTER:
        line = &g_unlock_notice->line[0];
        line->text = g_unlock_character_texts[lang];
        line->scale = TEXT_SCALE;
        line->color = TEXT_COLOR;
        line->center = 1;
        line = &g_unlock_notice->line[1];
        line->text = g_character_full_names[id];
        line->scale = NAME_SCALE;
        line->color = NAME_COLOR;
        line->center = 1;
        g_unlock_notice->count = 2;
        g_unlock_notice->rows = 2;
        if (id != SC_CHAR_MAXI_TWO_NUNCHAKU)
            versus_screen_load_portrait(id * 4 + 1, g_unlock_notice->base);
        else
            versus_screen_load_portrait(DEFAULT_PORTRAIT, g_unlock_notice->base);
        g_unlock_notice->tex = versus_screen_upload_portrait(1, g_unlock_notice->base, 0x80000001);
        texture = &g_texture_table[g_unlock_notice->tex];
        g_unlock_notice->w = PORTRAIT_WIDTH;
        g_unlock_notice->h = PORTRAIT_HEIGHT;
        g_unlock_notice->tw = PORTRAIT_TEXTURE_SIZE;
        g_unlock_notice->th = PORTRAIT_TEXTURE_SIZE;
        g_unlock_notice->tsp = PORTRAIT_TSP;
        g_unlock_notice->tcw = TEX_ADDR(texture) | 0x4000000;
        g_unlock_notice->y = 220.0f;
        g_unlock_notice->zoom = 0.7f;
        g_unlock_notice->scale = 1.3f;
        g_unlock_notice->voice = CHARACTER_VOICE;
        break;
    /* The preview picture of the stage. */
    case SC_UNLOCK_STAGE:
        line = &g_unlock_notice->line[0];
        line->text = g_unlock_stage_texts[lang];
        line->scale = 1.0f;
        line->color = TEXT_COLOR;
        line->center = 1;
        line = &g_unlock_notice->line[1];
        line->text = g_unlock_stage_names[id];
        line->scale = NAME_SCALE;
        line->color = NAME_COLOR;
        line->center = 1;
        g_unlock_notice->count = 2;
        g_unlock_notice->rows = 2;
        jpeg_decode(g_stage_preview_data[id], g_stage_preview_size[id], g_unlock_notice->base, out);
        texture_id =
            scroll_load_texture(256, 128, SC_TEXTURE_YUV, 0x80000001, g_unlock_notice->base);
        g_unlock_notice->tex = (unsigned short)texture_id;
        texture = &g_texture_table[g_unlock_notice->tex];
        g_unlock_notice->w = STAGE_WIDTH;
        g_unlock_notice->h = STAGE_HEIGHT;
        g_unlock_notice->tw = PORTRAIT_TEXTURE_SIZE;
        g_unlock_notice->th = 128.0f;
        g_unlock_notice->tsp = STAGE_TSP;
        g_unlock_notice->tcw = TEX_ADDR(texture);
        g_unlock_notice->y = 200.0f;
        break;
    case SC_UNLOCK_COSTUME:
        line = &g_unlock_notice->line[0];
        line->text = g_unlock_costume_texts_1[lang];
        line->scale = TEXT_SCALE;
        line->color = TEXT_COLOR;
        line->center = 1;
        line = &g_unlock_notice->line[1];
        line->text = g_unlock_costume_texts_2[lang];
        line->scale = TEXT_SCALE;
        line->color = TEXT_COLOR;
        line->center = 1;
        line = &g_unlock_notice->line[2];
        line->text = g_character_full_names[id];
        line->scale = NAME_SCALE;
        line->color = NAME_COLOR;
        line->center = 1;
        line = &g_unlock_notice->line[3];
        line->text = g_unlock_costume_texts_3[lang];
        line->scale = TEXT_SCALE;
        line->color = TEXT_COLOR;
        line->center = 1;
        line = &g_unlock_notice->line[4];
        line->text = g_unlock_costume_texts_4[lang];
        line->scale = TEXT_SCALE;
        line->color = TEXT_COLOR;
        line->center = 1;
        g_unlock_notice->count = 5;
        g_unlock_notice->rows = 5;
        g_unlock_notice->scale = 1.0f;
        if (id != SC_CHAR_MAXI_TWO_NUNCHAKU)
            versus_screen_load_portrait(id * 4 + 1, g_unlock_notice->base);
        else
            versus_screen_load_portrait(DEFAULT_PORTRAIT, g_unlock_notice->base);
        g_unlock_notice->tex = versus_screen_upload_portrait(1, g_unlock_notice->base, 0x80000001);
        texture = &g_texture_table[g_unlock_notice->tex];
        g_unlock_notice->w = PORTRAIT_WIDTH;
        g_unlock_notice->h = PORTRAIT_HEIGHT;
        g_unlock_notice->tw = PORTRAIT_TEXTURE_SIZE;
        g_unlock_notice->th = PORTRAIT_TEXTURE_SIZE;
        g_unlock_notice->tsp = PORTRAIT_TSP;
        g_unlock_notice->tcw = TEX_ADDR(texture) | 0x4000000;
        g_unlock_notice->y = 190.0f;
        g_unlock_notice->zoom = 0.55f;
        break;
    case 3:
        break;
    case SC_UNLOCK_EXHIBITION:
        line = &g_unlock_notice->line[0];
        line->text = g_unlock_enbu_texts_1[lang];
        line->scale = TEXT_SCALE;
        line->color = TEXT_COLOR;
        line->center = 1;
        line = &g_unlock_notice->line[1];
        line->text = g_unlock_enbu_texts_2[lang];
        line->scale = TEXT_SCALE;
        line->color = TEXT_COLOR;
        line->center = 1;
        line = &g_unlock_notice->line[2];
        line->text = g_unlock_enbu_texts_3[lang];
        line->scale = TEXT_SCALE;
        line->color = TEXT_COLOR;
        line->center = 1;
        line = &g_unlock_notice->line[3];
        line->text = g_character_full_names[id];
        line->scale = NAME_SCALE;
        line->color = NAME_COLOR;
        line->center = 1;
        g_unlock_notice->count = 4;
        g_unlock_notice->rows = 4;
        g_unlock_notice->scale = 1.2f;
        if (id != SC_CHAR_MAXI_TWO_NUNCHAKU)
            versus_screen_load_portrait(id * 4 + 1, g_unlock_notice->base);
        else
            versus_screen_load_portrait(DEFAULT_PORTRAIT, g_unlock_notice->base);
        g_unlock_notice->tex = versus_screen_upload_portrait(1, g_unlock_notice->base, 0x80000001);
        texture = &g_texture_table[g_unlock_notice->tex];
        g_unlock_notice->w = PORTRAIT_WIDTH;
        g_unlock_notice->h = PORTRAIT_HEIGHT;
        g_unlock_notice->tw = PORTRAIT_TEXTURE_SIZE;
        g_unlock_notice->th = PORTRAIT_TEXTURE_SIZE;
        g_unlock_notice->tsp = PORTRAIT_TSP;
        g_unlock_notice->tcw = TEX_ADDR(texture) | 0x4000000;
        g_unlock_notice->y = 195.0f;
        g_unlock_notice->zoom = 0.55f;
        break;
    /* A mode, or a hint of four lines. No picture. */
    case SC_UNLOCK_FEATURE:
        if (id < FIRST_GUIDE_NOTICE) {
            line = &g_unlock_notice->line[0];
            line->text = g_unlock_mode_texts[lang];
            line->scale = TEXT_SCALE;
            line->color = TEXT_COLOR;
            line = &g_unlock_notice->line[1];
            line->text = g_unlock_feature_names[id];
            line->scale = 1.3f;
            line->color = NAME_COLOR;
            g_unlock_notice->count = 2;
            g_unlock_notice->rows = 2;
        } else {
            g_unlock_notice->count = 4;
            g_unlock_notice->rows = 4;
            for (i = 0; i < 4; i++) {
                line = &g_unlock_notice->line[i];
                line->text = g_unlock_guide_texts[lang][id - FIRST_GUIDE_NOTICE][i];
                line->scale = TEXT_SCALE;
                line->color = TEXT_COLOR;
            }
        }
        g_unlock_notice->scale = 1.2f;
        break;
    }
    bgm_play(SC_BGM_UNLOCK_NOTICE);
}

/* Draws the notice; returns 1 when the player presses Start, which is possible after 300 frames. The picture
 * shrinks from 100 times its size to its place in 30 frames, and the announcer speaks at frame 90. */
int unlock_notice_update(void)
{
    TextState saved;
    Pad *pad;
    float height;
    float y;
    int i;

    saved = g_text_state;
    if (g_unlock_notice->frame == VOICE_FRAME)
        sound_play_announcer(g_unlock_notice->voice);
    height = g_unlock_notice->scale * g_unlock_notice->rows * 26.0f + 20.0f;
    if (g_unlock_notice->kind == SC_UNLOCK_FEATURE)
        y = 280.0f - height / 2.0f;
    else
        y = 410.0f - height;
    {
        unsigned int colors[9];
        Box box;
        Colors edge;
        Color glow;

        /* The panel, with a pulsing centre. */
        edge = g_unlock_notice_edge_colors;
        glow.w = 0xE03030E0;
        glow.b[3] = math_sin_turns(g_system_tick / 60.0f) * 80.0f + 160.0f;
        colors[8] = glow.w;
        colors[4] = colors[5] = colors[6] = colors[7] = 0x20000080;
        colors[1] = SC_COLOR_LIGHT_GREY;
        colors[3] = SC_COLOR_GREY;
        colors[0] = colors[2] = 0xFF808080;
        box.x = 50.0f;
        box.y = y;
        box.w = 540.0f;
        box.h = height;
        box.z = 5.0f;
        menu_draw_gradient_box(&box, 12.0f, colors, &edge);
    }
    text_printf(s_unlock_notice_fmt_text_style, 7);
    text_printf(s_unlock_notice_fmt_depth, 100.0f);
    for (i = 0; i < g_unlock_notice->count; i++) {
        /* The lines. */
        WindowLine *line = &g_unlock_notice->line[i];

        text_printf(s_unlock_notice_fmt_line_scale, line->scale);
        text_set_color(line->color);
        if (line->center) {
            float w = text_measure(line->text);

            text_set_position(SC_SCREEN_CENTER_X - w / 2.0f,
                              y + (g_unlock_notice->scale * LINE_HEIGHT + LINE_GAP) * i + 15.0f);
        } else {
            text_set_position(60.0f,
                              y + (g_unlock_notice->scale * LINE_HEIGHT + LINE_GAP) * i + 15.0f);
        }
        text_printf(line->text);
    }
    scroll_draw();
    menu_draw_green_background();
    text_set_proportional(1);
    text_printf(s_unlock_notice_fmt_title_style, 255, 10.0f, 10);
    text_printf_centered(SC_SCREEN_CENTER_X, 50.0f, s_unlock_notice_congratulations);
    text_set_proportional(0);
    text_printf(s_unlock_notice_fmt_medium_font);
    if (g_system_tick % 8 / 4)
        text_printf(s_unlock_notice_fmt_color.s, 4);
    else
        text_printf(s_unlock_notice_fmt_color.s, 6);
    text_printf_centered(SC_SCREEN_CENTER_X, 100.0f, s_unlock_notice_fmt_subject,
                         g_unlock_notice_titles[g_unlock_notice->kind]);
    text_set_position(0.0f, 240.0f);
    {
        TaRect rect;
        unsigned int colors[4];
        int frames;
        float zoom;

        /* The picture. */
        colors[0] = colors[1] = colors[2] = colors[3] = 0xFFFFFFFF;
        switch (g_unlock_notice->kind) {
        case SC_UNLOCK_CHARACTER:
        case SC_UNLOCK_STAGE:
        case SC_UNLOCK_COSTUME:
        case SC_UNLOCK_EXHIBITION:
            if (g_unlock_notice->frame > PICTURE_ZOOM_FRAMES)
                frames = PICTURE_ZOOM_FRAMES;
            else
                frames = g_unlock_notice->frame;
            zoom = 100.0f - frames / (float)PICTURE_ZOOM_FRAMES * (100.0f - g_unlock_notice->zoom);
            rect.u = 0.0f;
            rect.v = 0.0f;
            rect.du = g_unlock_notice->w / g_unlock_notice->tw;
            rect.dv = g_unlock_notice->h / g_unlock_notice->th;
            rect.w = g_unlock_notice->w * zoom;
            rect.h = g_unlock_notice->h * zoom;
            rect.x = SC_SCREEN_CENTER_X - rect.w / 2.0f;
            rect.y = g_unlock_notice->y - rect.h / 2.0f;
            rect.z = 200.0f;
            rect.color = colors;
            rect.tsp = g_unlock_notice->tsp;
            rect.tcw = g_unlock_notice->tcw;
            render_rect_translucent_textured(&rect);
            break;
        }
    }
    g_text_state = saved;
    pad = g_unlock_notice->pad;
    if (g_unlock_notice->frame > NOTICE_FRAMES) {
        replay_draw_exit_prompt(g_match_rule);
        if (pad->pressed & SC_PAD_START) {
            bgm_stop();
            return 1;
        }
    }
    g_unlock_notice->frame++;
    return 0;
}
