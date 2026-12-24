/* @unit 8c050840-8c051e40 @fill NOP:00 -round=zero -speed */
/* The ending: epilogue pictures and text, then the staff roll. */
#include "game/sc_gameplay_defs.h"
typedef struct {
    float x, y, z, w;
} Vec4;
typedef struct {
    char unk_00[16];
    unsigned short data[1];
} Img;
typedef struct {
    short count, unk_02, len[4];
    int pic[4];
    int text[1][18];
} Pics;
typedef struct {
    int mode, time;
    int *lines;
    Pics *pics;
    int unk_10, phase, tick, fade;
    int pic, step, shown;
    float gap, scroll, x;
    int side, wipe;
    int tex[4];
    int logo, line, hold, held;
    int len[4];
} Show;
typedef struct {
    unsigned pcw, isp, tsp, tcw;
    unsigned color, offset;
    unsigned pad[2];
} Header;
typedef struct {
    unsigned pcw;
    float x0, y0, z0;
    float x1, y1, z1;
    float x2, y2, z2;
    float x3, y3;
    int unk_30;
    int uv0, uv1, uv2;
} Sprite;
typedef struct {
    char pad_00[8];
    unsigned format;
    char pad_0C[16];
    unsigned addr;
    char pad_20[32];
} Tex;
typedef struct {
    float x, y, w, h, z;
} Box;
typedef struct {
    unsigned short held, pressed, c, d;
} Pad;
typedef struct {
    char unk_00[12];
    Pad *pad;
} Pads;
typedef struct {
    char unk_00[176];
    int mode;
    char unk_B4[12];
    int previous_main_mode;
    char unk_C4[40];
    int language;
} Game;
typedef struct {
    char unk_0000[23600];
    int character;
    char unk_5C34[7238];
    unsigned short gamepad_pressed;
} Main;
typedef struct {
    char unk_00[3];
    char shadow;
} Font;

#define prefetch(p) _builtin_prefetch(p)
#define QACR0 (*(unsigned *)0xff000038)
#define QACR1 (*(unsigned *)0xff00003c)

extern Show g_mode_work;
extern Game g_system;
extern int g_system_mode;
extern int g_ending_length;
extern unsigned *g_vertex_buffer_desc;
typedef struct {
    char unk_00[48];
    Tex tex[1];
} TexTable;
extern TexTable g_scroll_plane;
extern Pad *g_match_pads;
extern int g_work_ram;
extern Main *g_main_player;
extern char k_fmt_epilogue_text_current[], k_fmt_epilogue_text_next[],
    k_fmt_staff_roll_text_setup[];
extern Font g_text_state;
extern int (*g_ending_phase_table[])(void);

extern int render_pack_uv16(float u, float v);
extern int atol(char *s);
extern int character_is_unlocked(int n);
extern void scroll_reset(void);
extern unsigned short scroll_load_texture(int w, int h, int kind, int, char *);
extern void fade_start(int, int);
extern void bgm_fade_out(int);
extern void bgm_stop(void);
extern void bgm_play(int);
extern void file_queue_abort();
extern void select_load_data_start(int);
extern int stage_get_character_home(int);
extern void stage_load_start(int);
extern void text_set_font(int);
extern void text_set_color(unsigned);
extern void text_set_proportional(int);
extern void text_set_depth(float);
extern void text_set_scale_xy(float, float);
extern void title_draw_logo_sprite(float x, float y, float z, unsigned color, unsigned blend,
                                   float size);
extern float text_measure(char *fmt, ...);
extern float text_get_centered_x(float x, char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void render_fill_box(Box *, unsigned, int);
extern void render_line_wide(Vec4 *a, Vec4 *b, unsigned color, int mode, int n);
extern void render_line_gradient(Vec4 *a, Vec4 *b, unsigned, unsigned, int, int);
extern int text_printf(char *fmt, ...);
extern void mission_request_data_load(void);

/* The texture of the logo is cut into two halves of 128 by 64; pictures into tiles of 64 by 64. */
#define FILTER_BILINEAR 0x2000
#define LOGO_CENTER_X 100.0f
#define LOGO_WIDTH 128.0f
#define LOGO_HALF_HEIGHT 64.0f
#define PVR_SPRITE_STRIPS 0xa2840009
#define PVR_SPRITE_ISP 0x82400000
#define PVR_LOGO_TSP 0x949180e4
#define PVR_PICTURE_TSP 0x949180db
#define PVR_PICTURE_FORMAT 0x18000000
#define PVR_SPRITE_VERTEX 0xf0000000
#define SQ_AREA_SHIFT 24
#define SPRITE_HALF_BYTES 32
#define UV_1_0 0x3f800000
#define UV_1_1 0x3f803f80

#define SQ_AREA 0xe0000000

/* Draws the logo as two strips, scaled about its centre. */
void ending_draw_logo(float x, float y, float z, int tex, unsigned color, float scale)
{
    float w;
    float height;
    int i;
    unsigned *queue;
    Header *p;
    unsigned filter;
    Sprite *sprite;

    if (0)
        sprite->x0 = x; /* SHC regalloc barrier */
    if (scale == 1.0f)
        filter = 0;
    else
        filter = FILTER_BILINEAR;
    x = x - scale * LOGO_CENTER_X;
    y = y - scale * 32.0f;
    if (0)
        p->color = color; /* SHC regalloc barrier */
    w = scale * LOGO_WIDTH;
    height = scale * LOGO_HALF_HEIGHT;
    queue = g_vertex_buffer_desc + 2;
    QACR0 = QACR1 = *queue >> SQ_AREA_SHIFT;
    p = (Header *)((*queue & SC_SQ_ADDRESS_MASK) | SQ_AREA);
    for (i = 0; i < 2; i++) {
        p->pcw = PVR_SPRITE_STRIPS;
        p->isp = PVR_SPRITE_ISP;
        p->tsp = filter | PVR_LOGO_TSP;
        p->tcw = g_scroll_plane.tex[tex].addr >> 3 & SC_PVR_TEXTURE_ADDRESS;
        p->color = color;
        p->offset = 0;
        prefetch(p);
        sprite = (Sprite *)++p;
        sprite->pcw = PVR_SPRITE_VERTEX;
        sprite->z0 = sprite->z1 = sprite->z2 = z;
        sprite->x0 = x + (float)i * w;
        sprite->y0 = y;
        sprite->x1 = x + (float)i * w + w;
        sprite->y1 = y;
        sprite->x2 = x + (float)i * w + w;
        sprite->y2 = y + height;
        sprite->x3 = x + (float)i * w;
        sprite->y3 = y + height;
        sprite->uv0 = render_pack_uv16(0.0f, (float)i * LOGO_HALF_HEIGHT / LOGO_WIDTH);
        sprite->uv1 = render_pack_uv16(1.0f, (float)i * LOGO_HALF_HEIGHT / LOGO_WIDTH);
        sprite->uv2 = render_pack_uv16(1.0f, (float)(i + 1) * LOGO_HALF_HEIGHT / LOGO_WIDTH);
        prefetch(sprite);
        prefetch((char *)sprite + SPRITE_HALF_BYTES);
        p = (Header *)++sprite;
    }
    {
        register unsigned end = SC_SQ_KEEP_MASK;
        *queue = (*queue & end) | ((unsigned)sprite & SC_SQ_ADDRESS_MASK);
    }
    if (0)
        file_queue_abort(&sprite, &queue); /* SHC regalloc barrier */
    if (0)
        sprite->x0 = z; /* SHC regalloc barrier */
    if (0)
        sprite->pcw = 0xf0000000; /* SHC regalloc barrier */
}

/* Lengths, in frames. */
#define EPILOGUE_LENGTH 2310
#define EPILOGUE_LENGTH_THEATER 2394
#define LAST_FADE_FRAMES 128
#define TEXTS 6

/* Staff roll: every line takes 40 pixels, and the gaps share what is left of the whole height. */
#define ROLL_LINE_HEIGHT 40
#define ROLL_HEIGHT 13088
#define IF_UNLOCKED_LENGTH 4
#define PICTURE_WIDTH 640
#define PICTURE_HEIGHT 320
#define PICTURE_FORMAT 2307
#define TEXT_LINES 18
#define LOGO_HEADER 32
#define LOGO_SIZE 128
#define LOGO_FORMAT 256
#define PICTURE_TOP 20.0f
#define PICTURE_BOTTOM 340.0f
#define PICTURE_RIGHT 640.0f
#define TILE 64.0f
#define FADE_FRAMES 96
#define FADE_ALREADY_OVER 97
#define BGM_FADE_FRAMES 768
#define PICTURE_FADE_FRAMES 64
#define PICTURE_FADE_STEP 3.984375f /* 255/64 */
#define FULL_ALPHA 255
#define NEXT_PICTURE_DEPTH 3.0f
#define PICTURE_DEPTH 2.0f
#define WHITE_WITHOUT_ALPHA 0xffffff
#define OPAQUE_WHITE 0xffffffff
#define EPILOGUE_FONT 4
#define TEXT_LIGHT 232
#define TEXT_LIGHT_F 232.0f
#define TEXT_FADE_FRAMES 64.0f
#define OPAQUE_BLACK 0xff000000
#define TEXT_Y 356
#define TEXT_LINE_HEIGHT 32
#define LINES_PER_TEXT 3
#define STOP_LOADING_FRAME 48

/* Reads the script: counts its lines and loads the pictures it names. */
void ending_load_script(void)
{
    int logo;

    Show *show = &g_mode_work;
    int *from;
    int *to;
    int height;
    int gaps;
    int pic_no;
    int row;
    unsigned unused_uc;
    int pic_count;
    int img;
    Pics *pics;
    int base;
    char *line;
    int text;
    int address;
    show->phase = 0;
    show->tick = 0;
    show->fade = 0;
    show->pic = 0;
    if (g_system.mode == SC_MODE_ENDING_INIT)
        g_ending_length = EPILOGUE_LENGTH;
    else
        g_ending_length = EPILOGUE_LENGTH_THEATER;
    from = show->lines;
    to = from;
    from++;
    base = (int)to;
    to++;
    gaps = 0;
    height = 0;
    while (*from) {
        address = *from++;
        address += (int)base;
        line = (char *)address;
        *to++ = address;
        if (line[0] == '@') {
            switch (line[1]) {
            case 's':
                gaps++;
                break;
            case 'S':
                height = height + atol(line + 2) * 2;
                break;
            case '#':
                if (character_is_unlocked(atol(line + 2)) == 0) {
                    to--;
                    continue;
                } else {
                    to[-1] = (int)(line += IF_UNLOCKED_LENGTH);
                }
                break;
            }
        }
        height += ROLL_LINE_HEIGHT;
    }
    *to = 0;
    show->gap = (float)(ROLL_HEIGHT - height) / (float)gaps;
    scroll_reset();
    pics = show->pics;
    pic_count = pics->count;
    show->step = (g_ending_length - LAST_FADE_FRAMES) / TEXTS;
    show->shown = 0;
    show->len[0] = pics->len[0];
    show->len[1] = pics->len[1];
    show->len[2] = pics->len[2];
    show->len[3] = pics->len[3];
    for (pic_no = 0; pic_no < pic_count; pic_no++) {
        img = pics->pic[pic_no];
        img += (int)pics;
        show->tex[pic_no] = scroll_load_texture(PICTURE_WIDTH, PICTURE_HEIGHT, PICTURE_FORMAT, 0,
                                                (char *)(img + (int)((Img *)0)->data));
    }
    show->hold = (g_ending_length - LAST_FADE_FRAMES) / TEXTS;
    show->held = 0;
    show->line = 0;
    for (row = 0; row < TEXT_LINES; row++) {
        text = pics->text[g_system.language - 1][row];
        text += (int)pics;
        pics->text[g_system.language - 1][row] = text;
    }
    img = (int)show->lines;
    img = (int)((int)img + *(int *)img);
    img = (int)((int)img + LOGO_HEADER);
    show->logo = scroll_load_texture(LOGO_SIZE, LOGO_SIZE, LOGO_FORMAT, 1, (char *)img);
    show->lines++;
    if (g_system.mode == SC_MODE_ENDING_INIT)
        fade_start(SC_FADE_FROM_WHITE, FADE_FRAMES);
    else
        fade_start(SC_FADE_FROM_BLACK, FADE_FRAMES);
}

/* Tiles a picture over the screen.
   The `if (0)` lines make no code: they are matching aids that settle register choices. */
void ending_draw_picture(int picture, float z, unsigned color)
{
    int tex;
    unsigned *queue;
    Header *p;
    float y;
    float x;
    float unused_g;
    Sprite *sprite;

    tex = g_mode_work.tex[picture];
    queue = g_vertex_buffer_desc + 2;
    QACR0 = QACR1 = *queue >> SQ_AREA_SHIFT;
    p = (Header *)((*queue & SC_SQ_ADDRESS_MASK) | SQ_AREA);
    if (0)
        tex++; /* SHC regalloc barrier */
    if (0)
        tex++; /* SHC regalloc barrier */
    for (y = PICTURE_TOP; y < PICTURE_BOTTOM; y += TILE) {
        for (x = 0.0f; x < PICTURE_RIGHT; x += TILE) {
            p->pcw = PVR_SPRITE_STRIPS;
            p->isp = PVR_SPRITE_ISP;
            p->tsp = PVR_PICTURE_TSP;
            p->tcw =
                g_scroll_plane.tex[tex].addr >> 3 & SC_PVR_TEXTURE_ADDRESS | PVR_PICTURE_FORMAT;
            p->color = color;
            p->offset = 0;
            prefetch(p);
            sprite = (Sprite *)++p;
            sprite->pcw = PVR_SPRITE_VERTEX;
            sprite->z0 = sprite->z1 = sprite->z2 = z;
            sprite->x0 = x;
            sprite->y0 = y;
            sprite->x1 = x + TILE;
            sprite->y1 = y;
            sprite->x2 = x + TILE;
            sprite->y2 = y + TILE;
            sprite->x3 = x;
            sprite->y3 = y + TILE;
            sprite->uv0 = 0;
            sprite->uv1 = UV_1_0;
            sprite->uv2 = UV_1_1;
            prefetch(sprite);
            prefetch((char *)sprite + SPRITE_HALF_BYTES);
            p = (Header *)++sprite;
            tex++;
        }
    }
    if (0)
        sprite->uv1 = 0xa2840009; /* SHC regalloc barrier */
    if (0)
        sprite->uv1 = 0xa2840009; /* SHC regalloc barrier */
    if (0)
        sprite->uv1 = 0xa2840009; /* SHC regalloc barrier */
    if (0)
        sprite->uv1 = 0x949180db; /* SHC regalloc barrier */
    if (0)
        sprite->uv1 = 0x949180db; /* SHC regalloc barrier */
    if (0)
        sprite->uv1 = 0x949180db; /* SHC regalloc barrier */
    if (0)
        sprite->uv1 = SC_PVR_TEXTURE_ADDRESS; /* SHC regalloc barrier */
    if (0)
        sprite->uv1 = SC_PVR_TEXTURE_ADDRESS; /* SHC regalloc barrier */
    if (0)
        sprite->uv1 = 0x82400000; /* SHC regalloc barrier */
    {
        register unsigned end = SC_SQ_KEEP_MASK;
        *queue = (*queue & end) | ((unsigned)sprite & SC_SQ_ADDRESS_MASK);
    }
}

/* The first part: pictures that fade into each other over three lines of text. */
int ending_epilogue_update(void)
{
    Show *show = &g_mode_work;
    int tick = show->tick++;
    int pic;
    unsigned unused_c3;
    int line;
    unsigned colour;
    int next;
    int held;
    int row;
    unsigned fade_in;
    int text_y;
    int hold;
    int shown;
    int row1;
    int unused_i2;
    int text_y1;
    register int text_y2;
    unsigned pic_alpha;
    register unsigned unused_c2;
    unsigned fade_out;
    register int unused_b2;
    float unused_f;
    register int unused_q;

    /* SHC regalloc barrier */
    if (tick >= FADE_FRAMES && g_mode_work.fade == 0) {
        if (0)
            show->fade = 0;
        if (g_match_pads->pressed & 0x8000) {
            if (0)
                show->gap = (float)held; /* SHC regalloc barrier */
            if (g_system.mode == SC_MODE_ENDING || g_system.mode == SC_MODE_MISSION) {
                show->fade = FADE_ALREADY_OVER;
            } else if (tick < g_ending_length - FADE_FRAMES) {
                show->fade = 1;
                fade_start(SC_FADE_TO_BLACK, FADE_FRAMES);
                bgm_fade_out(BGM_FADE_FRAMES);
            }
        }
    }
    pic = show->pic;
    if (pic + 1 < show->pics->count) {
        shown = show->shown++;
        if (shown > show->step * show->len[pic]) {
            pic_alpha =
                (unsigned)((float)(shown - show->step * show->len[pic]) * PICTURE_FADE_STEP);
            if (pic_alpha > FULL_ALPHA)
                pic_alpha = FULL_ALPHA;
            {
                float z = NEXT_PICTURE_DEPTH;
                ending_draw_picture(pic + 1, z, pic_alpha << 24 | WHITE_WITHOUT_ALPHA);
            }
        }
        if (shown >= show->step * show->len[pic] + PICTURE_FADE_FRAMES) {
            show->pic = ++pic;
            show->shown = PICTURE_FADE_FRAMES;
        }
    }
    ending_draw_picture(pic, PICTURE_DEPTH, OPAQUE_WHITE);
    line = show->line;
    held = show->held++;
    text_set_font(EPILOGUE_FONT);
    hold = show->hold;
    next = line + 1;
    if (line < TEXTS) {

        if (held <= hold) {
            fade_in = (unsigned)((float)held * TEXT_LIGHT_F / TEXT_FADE_FRAMES);
            if (fade_in > TEXT_LIGHT)
                fade_in = TEXT_LIGHT;
            colour = fade_in << 16 | fade_in << 8 | fade_in | OPAQUE_BLACK;
            text_y = TEXT_Y;
            for (row = 0; row < LINES_PER_TEXT; row++) {
                text_printf_centered(
                    SC_VIEW_CENTER_X, (float)(TEXT_Y + row * TEXT_LINE_HEIGHT),
                    k_fmt_epilogue_text_current, colour,
                    show->pics->text[g_system.language - 1][line * LINES_PER_TEXT + row]);
            }
        } else {
            fade_out =
                (unsigned)(-((float)(held - hold) * TEXT_LIGHT_F / (show->hold, TEXT_FADE_FRAMES)) +
                           TEXT_LIGHT_F);
            if (fade_out > TEXT_LIGHT)
                fade_out = TEXT_LIGHT;
            else if ((int)fade_out < 0)
                fade_out = 0;
            if (0)
                held = (int)&((int *)held)[line * 3]; /* SHC regalloc barrier */
            colour = fade_out << 16 | fade_out << 8 | fade_out | OPAQUE_BLACK;
            text_y1 = TEXT_Y;
            for (row1 = 0; row1 < LINES_PER_TEXT; row1++) {
                text_printf_centered(
                    SC_VIEW_CENTER_X, (float)(TEXT_Y + row1 * TEXT_LINE_HEIGHT),
                    k_fmt_epilogue_text_current, colour,
                    show->pics->text[g_system.language - 1][line * LINES_PER_TEXT + row1]);
            }
            if (next < TEXTS) {
                fade_out = TEXT_LIGHT - fade_out;
                colour = fade_out << 16 | fade_out << 8 | fade_out | OPAQUE_BLACK;
                text_y2 = TEXT_Y;
                for (row = 0; row < LINES_PER_TEXT; row++) {
                    text_printf_centered(
                        SC_VIEW_CENTER_X, (float)(TEXT_Y + row * TEXT_LINE_HEIGHT),
                        k_fmt_epilogue_text_next, colour,
                        show->pics->text[g_system.language - 1][next * LINES_PER_TEXT + row]);
                }
            }
        }
    }
    if (held >= show->hold + PICTURE_FADE_FRAMES) {
        show->line = next;
        show->held = PICTURE_FADE_FRAMES;
    }
    if (tick >= g_ending_length || g_mode_work.fade > FADE_FRAMES) {
        if (g_system.mode != SC_MODE_ENDING && g_system.mode != SC_MODE_MISSION &&
            tick >= g_ending_length) {
            bgm_stop();
            file_queue_abort();
            if (g_system.previous_main_mode == SC_MODE_CHARACTER_SELECT)
                select_load_data_start(g_work_ram);
            else
                stage_load_start(stage_get_character_home(g_main_player->character));
        }
        return 1;
    }
    if (0)
        ; /* SHC regalloc barrier */
    if (show->fade == STOP_LOADING_FRAME) {

        bgm_stop();
        file_queue_abort();
        if (g_system.previous_main_mode == SC_MODE_CHARACTER_SELECT)
            select_load_data_start(g_work_ram);
        else
            stage_load_start(stage_get_character_home(g_main_player->character));
    }
    if (show->fade > 0)
        show->fade++;
    return 0;
}

/* The staff roll: black bars frame the picture, and the lines slide in from the sides during the first 640 frames. */
#define STAFF_ROLL_BGM 34
#define PICTURE_LIGHT 255
#define PICTURE_LIGHT_LEAST 128
#define SIDE_BAR_MOST 80.0f
#define TOP_BAR_MOST 64.0f
#define SCREEN_WIDTH 640.0f
#define BAR_FRAMES 512.0f
#define BAR_DEPTH 4.0f
#define BAR_SCALE 4.0f
#define SCREEN_HEIGHT 480.0f
#define BAR_TOP_Y 20.0f
#define BAR_BOTTOM_Y 440.0f
#define ROLL_DEPTH 5.0f
#define SHADOW_DEPTH 4.0f
#define SHADOW_OFFSET 5.0f
#define SHADOW_COLOR 0x80000000
#define ROLL_START_Y 84.0f
#define ROLL_START_FRAME 840
#define ROLL_SPEED 2.0f
#define ROLL_TEXT_HEIGHT 1.25f
#define ROLL_BOTTOM 512.0f
#define ROLL_TOP (-48.0f)
#define LOGO_TOP (-128.0f)
#define LOGO_BOTTOM 480.0f
#define LOGO_Y 32.0f
#define LOGO_SHADOW_Y 37.0f
#define LOGO_SCALE 1.5f
#define RULE_EXTRA_WIDTH 32.0f
#define RULE_EXTRA_LEFT 16.0f
#define RULE_Y 26.0f
#define RULE_SHADOW_Y 31.0f
#define RULE_END_COLOR 0xff606060
#define TITLE_Y 22.0f
#define TITLE_GLOW_COLOR 0x94000000
#define TITLE_STOP_Y 220.0f
#define SLIDE_FRAMES 640
#define SLIDE_FRAMES_F 640.0f
#define SLIDE_SPEED 0.8f
#define TEXT_LEFT 120.0f
#define TEXT_RIGHT 410.0f
#define SHADOW_X 325.0f
#define SHADOW_LEFT 125.0f
#define SHADOW_RIGHT 415.0f
#define SCREEN_CENTER 320
#define SHADOW_CENTER 325
#define ROLL_STEP 40.0f
#define ROLL_FADE_FRAME 7640
#define ROLL_END_FRAME 7768
#define ROLL_FADE_FRAMES 128
#define ROLL_BGM_FADE_FRAMES 1024
#define ROLL_STOP_FRAME 64

/* Draws the staff roll over the last picture, framed by black bars that close at the end. A line that starts with '@'
 * is a command: s a gap, S a skip, L the logo, U an underlined heading, E the title logo at the end, W the closing
 * bars, C a colour. During the first 640 frames the lines slide in from both sides. Returns 1 when it is over; Start
 * leaves early. */
int ending_staff_roll_update(void)
{
    Show *show = &g_mode_work;
    int tick = show->tick++;
    Box bar;
    Vec4 line_from;
    float scale_y;
    Vec4 line_to;
    float tick_f;
    float side_bar;
    float top_bar;
    register float unused_x;
    float unused_g;
    int grey;
    float roll_y;
    int *text;
    float scale_x;
    float line_y;
    char *line;
    float wide;
    float left;
    float shadow_y;
    float right;
    float unused_fy31;
    float speed;
    float rule_y;
    int color;
    int slide;
    float scroll;

    if (tick <= 0) {
        show->fade = 0;
        show->wipe = 0;
        if (0)
            scale_x = 0.0f; /* SHC regalloc barrier */
        show->scroll = 0.0f;
        bgm_stop();
        file_queue_abort();
    } else if (tick == 1) {
        bgm_play(STAFF_ROLL_BGM);
    }
    grey = PICTURE_LIGHT - tick / 2 > PICTURE_LIGHT_LEAST ? PICTURE_LIGHT - tick / 2
                                                          : PICTURE_LIGHT_LEAST;
    {
        unsigned unused_g = grey << 16 | grey << 8 | grey | OPAQUE_BLACK;
        ending_draw_picture(show->pics->count - 1, PICTURE_DEPTH, unused_g);
    }

    if ((tick_f = (float)tick, show->wipe == 0)) {
        side_bar = SIDE_BAR_MOST > tick_f * SCREEN_WIDTH / BAR_FRAMES / 2.0f
                       ? tick_f * SCREEN_WIDTH / BAR_FRAMES / 2.0f
                       : SIDE_BAR_MOST;
        top_bar = TOP_BAR_MOST > tick_f / 2.0f ? tick_f / 2.0f : TOP_BAR_MOST;
    } else {
        side_bar = (float)(++show->wipe << 2) * SCREEN_WIDTH / BAR_FRAMES + SIDE_BAR_MOST;
        top_bar = (float)(show->wipe << 2) + TOP_BAR_MOST;
    }
    /* The four black bars. */
    bar.z = BAR_DEPTH;
    bar.w = side_bar / BAR_SCALE;
    bar.h = SCREEN_HEIGHT;
    bar.x = 0.0f;
    bar.y = 0.0f;
    if (0)
        show->x = left; /* SHC regalloc barrier */
    render_fill_box(&bar, OPAQUE_BLACK, 0);
    bar.x = SCREEN_WIDTH - bar.w;
    render_fill_box(&bar, OPAQUE_BLACK, 0);
    bar.x = 0.0f;
    bar.y = BAR_TOP_Y;
    bar.w = SCREEN_WIDTH;
    bar.h = top_bar / BAR_SCALE;
    render_fill_box(&bar, OPAQUE_BLACK, 0);
    bar.y = BAR_BOTTOM_Y - bar.h;
    render_fill_box(&bar, OPAQUE_BLACK, 0);
    text_set_depth(ROLL_DEPTH);
    roll_y = ROLL_START_Y;
    scroll = show->scroll;
    speed = tick > ROLL_START_FRAME ? ROLL_SPEED : 0.0f;
    text = show->lines;
    show->side = 0;
    while ((line = (char *)*text++)) {
        scale_x = 1.0f;
        scale_y = ROLL_TEXT_HEIGHT;
        line_y = roll_y - scroll;
        if (line_y > ROLL_BOTTOM)
            break;
        /* A command? */
        if (*line == '@') {
            line++;
            color = SC_COLOR_WHITE;
            line++;
            switch (line[-1]) {
            case 's':
                roll_y += show->gap;
                goto next;
            case 'S':
                roll_y = roll_y + (float)atol(line) * 2.0f;
                goto next;
            case 'L':
                if (line_y >= LOGO_TOP && line_y <= LOGO_BOTTOM) {
                    ending_draw_logo(show->x, line_y + LOGO_Y, ROLL_DEPTH, show->logo, color,
                                     LOGO_SCALE);
                    ending_draw_logo(show->x + SHADOW_OFFSET, line_y + LOGO_SHADOW_Y, SHADOW_DEPTH,
                                     show->logo, SHADOW_COLOR, LOGO_SCALE);
                }
                show->side ^= 1;
                goto next;
            case 'U':
                scale_y = 1.0f;
                line++;
                if (line_y > ROLL_TOP && line_y < ROLL_BOTTOM) {
                    text_set_proportional(1);
                    wide = text_measure(line) + RULE_EXTRA_WIDTH;
                    left = text_get_centered_x(320.0f, line) - RULE_EXTRA_LEFT;
                    line_from.x = left;
                    line_from.y = rule_y = line_y + RULE_Y;

                    line_from.z = ROLL_DEPTH;
                    line_to.x = 320.0f;
                    line_to.y = rule_y;
                    if (0) {
                        int unused_side = show->side;
                        show->side = unused_side;
                    } /* SHC regalloc barrier */
                    line_to.z = ROLL_DEPTH;
                    render_line_gradient(&line_from, &line_to, RULE_END_COLOR, color, 0, 2);
                    line_from.x = 320.0f;
                    line_from.y = rule_y;
                    line_from.z = ROLL_DEPTH;
                    right = wide + left;
                    line_to.x = right;
                    line_to.y = rule_y;
                    line_to.z = ROLL_DEPTH;
                    render_line_gradient(&line_from, &line_to, color, RULE_END_COLOR, 0, 2);
                    line_from.x = left + SHADOW_OFFSET;
                    line_from.y = line_y + RULE_SHADOW_Y;
                    line_from.z = SHADOW_DEPTH;
                    line_to.x = right + SHADOW_OFFSET;
                    line_to.y = line_y + RULE_SHADOW_Y;
                    line_to.z = SHADOW_DEPTH;
                    render_line_wide(&line_from, &line_to, SHADOW_COLOR, 2, 2);
                }
                text_set_color(color);
                break;
            case 'E':
                title_draw_logo_sprite(320.0f, line_y + TITLE_Y, ROLL_DEPTH, color,
                                       TITLE_GLOW_COLOR, 1.0f);
                if (line_y <= TITLE_STOP_Y)
                    speed = 0.0f;
                goto next;
            case 'W':
                if (show->wipe == 0)
                    show->wipe = 1;
                goto next;
            case 'C':
                switch (atol(line)) {
                case 0:
                    text_set_color(color);
                    break;
                case 1:
                    color = SC_COLOR_CYAN;
                    text_set_color(color);
                    break;
                case 2:
                    color = SC_COLOR_YELLOW;
                    text_set_color(color);
                    break;
                }
                line += 2;
                break;
            default:
                goto next;
            }
        }
        if (line_y > ROLL_TOP && line_y < ROLL_BOTTOM) {
            text_set_depth(ROLL_DEPTH);
            text_set_proportional(1);
            text_printf(k_fmt_staff_roll_text_setup);
            g_text_state.shadow = 1;
            text_set_scale_xy(scale_x, scale_y);
            shadow_y = line_y + SHADOW_OFFSET;
            /* Draw the line and its shadow, sliding in at first. */
            if (tick > SLIDE_FRAMES) {
                text_printf_centered(SC_VIEW_CENTER_X, line_y, line, TEXT_LEFT, TEXT_RIGHT);
                text_set_color(SHADOW_COLOR);
                text_set_depth(SHADOW_DEPTH);
                text_printf_centered(SHADOW_X, shadow_y, line, SHADOW_LEFT, SHADOW_RIGHT);
            } else {
                slide = (int)((SLIDE_FRAMES_F - tick_f) * SLIDE_SPEED);
                if (0)
                    shadow_y = 0.0f; /* SHC regalloc barrier */
                show->x = (float)(SCREEN_CENTER - slide);
                if (show->side == 0) {
                    text_printf_centered((float)(slide + SCREEN_CENTER), line_y, line);
                    text_set_color(SHADOW_COLOR);
                    text_set_depth(SHADOW_DEPTH);
                    text_printf_centered((float)(slide + SHADOW_CENTER), shadow_y, line);
                } else {
                    text_printf_centered(show->x, line_y, line);
                    text_set_color(SHADOW_COLOR);
                    text_set_depth(SHADOW_DEPTH);
                    text_printf_centered(show->x + SHADOW_OFFSET, shadow_y, line);
                }
            }
            text_set_proportional(0);
            text_set_scale_xy(1.0f, 1.0f);
            show->side ^= 1;
        }
    next:
        roll_y = roll_y + ROLL_STEP;
    }
    show->scroll += speed;
    if (show->fade == 0) {
        if (tick >= ROLL_FADE_FRAME || (g_main_player->gamepad_pressed & SC_PAD_START)) {
            show->fade++;
            fade_start(SC_FADE_TO_BLACK, ROLL_FADE_FRAMES);
            if (g_main_player->gamepad_pressed & SC_PAD_START)
                bgm_fade_out(ROLL_BGM_FADE_FRAMES);
        }
    } else {
        if (show->fade++ > ROLL_FADE_FRAMES)
            return 1;
        else if (show->fade == ROLL_STOP_FRAME) {
            bgm_stop();
            file_queue_abort();
            if (g_system_mode != SC_MODE_MISSION)
                stage_load_start(stage_get_character_home(g_main_player->character));
            else
                mission_request_data_load();
        }
    }
    return tick > ROLL_END_FRAME;
}
/* Runs the current part and goes on to the next when it ends. */
int ending_update(void)
{
    Show *show = &g_mode_work;
    if (g_ending_phase_table[show->phase]()) {
        if (!(g_system_mode == SC_MODE_ENDING || g_system_mode == SC_MODE_MISSION))
            return 1;
        if ((unsigned)++show->phase < 2u)
            ;
        else
            return 1;
        show->tick = 0;
    }
    return 0;
}
