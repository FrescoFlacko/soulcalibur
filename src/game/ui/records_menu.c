/* @unit 8c0bea40-8c0c0360 @fill NOP:00 -round=zero -speed */
/* Options: the records pages; also the pad key check, the spectrum analysis and menu sprites. */
#include <machine.h>
#include <umachine.h>
#include "game/sc_ui_defs.h"

/* The record tables: ten rows, with the columns at fixed places. */
#define TABLE_ROWS 10 /* rows shown at once */
#define TABLE_HEADER_Y 128.0f
#define TABLE_TOP_Y 160.0f
#define TABLE_ROW_HEIGHT 20.0f
#define TABLE_LINE_Y 16.0f /* the line under a row */
#define RANK_X 40.0f
#define CHARACTER_X 128.0f
#define VALUE_X 306.0f /* first value: a rate, a time or a win count */
#define SECOND_VALUE_X 404.0f /* use counts */
#define THIRD_VALUE_X 474.0f
#define FOURTH_VALUE_X 544.0f
#define NAME_X 460.0f /* the player's name */
#define RANK_HEADER_COLOR 0xffff7709
#define CHARACTER_HEADER_COLOR 0xff1bcf92
#define SECOND_HEADER_COLOR 0xff245ef4
#define THIRD_HEADER_COLOR 0xffe81756
#define FOURTH_HEADER_COLOR 0xffece114
#define RANK_COLOR 0xffff9535
#define CHARACTER_COLOR 0xff31eeb0
#define NAME_COLOR 0xff85cefa /* names and the second value */
#define THIRD_VALUE_COLOR 0xfff59eb9
#define FOURTH_VALUE_COLOR 0xfff5f392
#define LINE_COLOR_LEFT 0xc0f08080
#define LINE_COLOR_RIGHT 0xc08080f0
#define EXIT_TEXT_COLOR 0xff7070e0
#define TABLE_TEXT_SCALE 0.8f
#define MAX_MINUTES 99 /* a longer time shows as 99'59"99 */
#define MAX_SECONDS 59
#define MAX_HUNDREDTHS 99
#define FRAMES_PER_SECOND 60
#define MAX_PLAY_FRAMES 0x80befbc4 /* 9999 hours, 59 minutes and 59 seconds */
#define FIRST_HELP_TEXT 53 /* help line of the first page */
#define SPRITE_COMMAND 0xA0800009 /* sprite with a texture */
#define SPRITE_ISP 0x8E400000
#define CONTROL_WORDS 8 /* words in a header */

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)
#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    int count, page, limit;
    union {
        int top;
        struct {
            int top : 32;
        } bits;
    } u;
} Select;
typedef struct {
    unsigned short held, pressed, unk_04, repeat;
} Buttons;
typedef struct {
    int unk_00;
    char *name;
    int unk_08[25];
} Character;
typedef struct {
    float x, y, z;
    int unk_0C;
} Point;
typedef struct {
    int character;
    float value;
} Rate;

typedef struct {
    int value;
    unsigned char character;
    unsigned char unk_05;
    char name[6];
} Record;

typedef struct {
    Record arcade[22]; /* 0x000 */
    Record unk_108[22];
    Record attack[22]; /* 0x210 */
    Record streak[22]; /* 0x318 */
    Record total[22]; /* 0x420 */
    unsigned short count[22][4]; /* 0x528 */
    short win[83][2]; /* 0x5D8 */
} Records;

typedef struct {
    short unk_00[2];
    short minute, second, hundredth, unk_0A;
} Time;

typedef struct {
    float left[0x800];
    float right[0x800]; /* 0x2000 */
    float x[0x800]; /* 0x4000 */
    float y[0x800]; /* 0x6000 */
    float sine[0x800]; /* 0x8000 */
    int order[1]; /* 0xA000 */
} Table;

extern Buttons g_system_pad_merged;
extern Select g_records_select;
extern char *g_records_page_titles[];
extern Point g_records_line_points[2];
extern Records g_save_records;
extern Rate g_character_stats[2][21];
extern Character g_character_info_table[];
extern char *g_ranking_ordinals[];
extern int g_system_tick;
extern Table *g_fft_work;
extern char g_option_value_fmt[], g_option_small_scale_style[], g_records_text_style[],
    g_records_play_time_fmt[], g_records_page_number_fmt[], g_records_title_style[],
    g_records_usage_header_fmt[];
extern char g_records_row_style[], g_records_string_fmt[], g_records_scale_fmt[],
    g_records_rate_fmt[], g_records_count_fmt[], g_records_versus_header_fmt[];
extern char g_records_time_header_fmt, g_records_time_fmt[], g_records_wins_header_fmt,
    g_records_wins_fmt[], g_records_exit_text[];

int records_select_page(int row);
extern void sound_play_se(int kind, int number, int pitch, int player);
extern void text_reset(void);
extern void text_printf(char *fmt, ...);
extern unsigned int save_get_play_time(void);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void menu_draw_pulse_panel(float x, float y, float z, float w, float h, unsigned int color);
extern void render_line_gradient(Point *from, Point *to, unsigned int c, unsigned int d,
                                 unsigned int e, int f);
extern void math_split_time(Time *time, int value);
extern void option_set_help(int text, unsigned int color);
extern void render_fill_polygon(int count, Point *point, void *color, int kind, unsigned int mode);
int fft_transform(int n, float *x, float *y);
void menu_draw_arrows(float x, float y, float z, float w, float h, float gap, unsigned int buttons,
                      unsigned int flags, unsigned int color);

typedef struct {
    char unk_00[8];
    char flags;
} Entry;

extern Entry *g_records_survival_titles[];
extern char *input_get_button_layout(int port, int second, int layout);
extern void stats_build_use_rates(void);
extern void stats_build_win_rates(void);
extern int save_is_extra_mode_unlocked(int number);
extern int character_count_unlocked(void);

#define sqrtf(x) _builtin_sqrtf(x)
#define PI 3.14159265f

typedef struct {
    int unk_00[2];
    unsigned int format;
    int unk_0C[4];
    unsigned int address;
    int unk_20[8];
} PlayerTexture;

/* An untextured rectangle. */
typedef struct {
    unsigned int parameter;
    float ax, ay, az;
    float bx, by, bz;
    float cx, cy, cz;
    float dx, dy;
    int unk_30;
    unsigned int uv[3]; /* 0x34 */
} Quad;

typedef struct {
    unsigned char texture, palette;
    unsigned int uv[4]; /* 0x04 */
} Sprite;

extern float sinf(float angle);
extern int *g_fft_bit_reverse_order;
extern float *g_fft_sine_table;
extern char *g_vertex_buffer_desc;
extern PlayerTexture g_texture_table[];
unsigned int *menu_submit_sprite_header(unsigned int *out, unsigned char *sprite, int palette,
                                        unsigned int color, unsigned int mode);

#define SPLIT(q, n, by)               \
    {                                 \
        register unsigned int d = by; \
        q = n / d;                    \
        n -= q * d;                   \
    }
#define INSIDE(v, lo, hi) ((v) < (lo) || (v) > (hi) ? 0 : 1)

/* Store a key set if it uses each of the buttons 1 to 4. */
int pad_config_store_keys(int side, int kind, char *keys)
{
    register int i;
    register char *key = keys;
    register int missing = 30;
    register char *out;
    register unsigned int bit;

    for (i = 0; i < 8; i++) {
        bit = ~(1 << (unsigned char)*key);
        key++;
        missing &= bit;
    }
    if (!missing) {
        out = input_get_button_layout(side, kind, 3);
        for (i = 0; i < 8; i++)
            *out++ = *keys++;
    }
    return missing;
}

int records_open(void)
{
    stats_build_use_rates();
    stats_build_win_rates();
    return records_select_page(0);
}

int records_select_page(int row)
{
    int current = 0;
    register int count;

    if (save_is_extra_mode_unlocked(SC_RULE_EXTRA_SURVIVAL)) {
        count = 5;
        g_records_select.count = count;
        g_records_survival_titles[0]->flags = 32;
    } else {
        count = 4;
        g_records_select.count = count;
        g_records_survival_titles[0]->flags = 0;
    }
    if (row < 0)
        current = count;
    else if (row > count)
        ;
    else
        current = row;
    g_records_select.u.bits.top = 0;
    g_records_select.limit = character_count_unlocked() - 10;
    g_records_select.page = current;
    return current;
}

/* Records screen: win rates, use counts, best times and win streaks. */
int records_update(void)
{
    register int page;
    Record *record;
    Rate *rate;
    register unsigned int repeat;
    Select *select;
    register int limit;
    int result;
    register int down;
    register int top;
    register short(*wins)[2];
    register Record *list;
    register int zero = 0;
    register int v;
    register int i;
    register unsigned int minutes;
    int minus = -1;
    register float x;
    register Character *character;
    register Rate *rates;
    register int id;
    register unsigned int unit;
    register int dir;
    Time time;
    int second;
    int up;
    register int minute;
    register unsigned short(*counts)[4];
    register float y;
    register Point *line;
    int hundredth;
    unsigned int hours;
    register unsigned int frames;
    register Records *records;

    select = &g_records_select;
    repeat = g_system_pad_merged.repeat;
    if (g_system_pad_merged.pressed & SC_PAD_FACE)
        result = minus;
    else
        result = 0;
    /* Left and right change the page. */
    if (repeat & SC_PAD_LEFT)
        dir = minus;
    else if (repeat & SC_PAD_RIGHT)
        dir = 1;
    else
        dir = 0;
    page = select->page;
    if (dir) {
        page = records_select_page(page + dir);
        sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_1P, 0, SC_SE_VOICE_CURSOR_1P);
    }
    /* Up and down scroll the table. */
    if (repeat & SC_PAD_UP)
        dir = minus;
    else if (repeat & SC_PAD_DOWN)
        dir = 1;
    else
        dir = 0;
    limit = select->limit;
    top = select->u.top;
    if (dir) {
        top += dir;
        if (0)
            ; /* SHC regalloc barrier */
        if (top < 0)
            top = zero;
        else if (top > limit)
            top = limit;
        if (select->u.top != top) {
            select->u.top = top;
            sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_2P, 0, SC_SE_VOICE_CURSOR_2P);
        }
    }
    /* Which scroll arrows to show. */
    top--;
    up = INSIDE(top, 0, limit);
    top += 2;
    down = INSIDE(top, 0, limit);
    down |= up << 1;
    if (0)
        ; /* SHC regalloc barrier */
    line = g_records_line_points;
    character = g_character_info_table;
    records = &g_save_records;
    text_reset();
    text_printf(g_records_text_style, TABLE_TEXT_SCALE, 2);
    /* Header: total play time, page number and title. */
    frames = save_get_play_time();
    if (frames > MAX_PLAY_FRAMES)
        frames = MAX_PLAY_FRAMES;
    unit = FRAMES_PER_SECOND;
    frames /= unit;
    SPLIT(hours, frames, 3600);
    SPLIT(minutes, frames, 60);
    text_printf(g_records_play_time_fmt, 16.0f, 32.0f, 7, hours, minutes, frames);
    text_printf(g_records_page_number_fmt, 580.0f, 32.0f, 7, page + 1, select->count + 1);
    text_printf(g_records_title_style, 1.1f);
    text_printf_centered(SC_SCREEN_CENTER_X, 96.0f, g_option_value_fmt, 0xffe0c000,
                         g_records_page_titles[page]);
    y = TABLE_HEADER_Y;
    text_printf(g_option_small_scale_style, 1.0f);
    menu_draw_pulse_panel(32.0f, 152.0f, 1.0f / 0.00064f, 576.0f, 208.0f, 0xa0008080);
    menu_draw_arrows(SC_SCREEN_CENTER_X, 256.0f, 1.0f / 0.00062f, 200.0f, 64.0f, 10.0f, repeat,
                     down, 0xe0e00000);
    menu_draw_arrows(SC_SCREEN_CENTER_X, SC_SCREEN_CENTER_Y, 1.0f / 0.00062f, 600.0f, 64.0f, 16.0f,
                     repeat, 12, 0xe0e0e000);
    /* The table of the current page, TABLE_ROWS rows at a time. */
    switch (page) {
    case 0:
        /* Character usage rates. */
        rates = g_character_stats[0];
        wins = records->win;
        x = RANK_X;
        text_printf(g_records_usage_header_fmt, x, y, RANK_HEADER_COLOR, CHARACTER_HEADER_COLOR,
                    SC_COLOR_GREY, SECOND_HEADER_COLOR, THIRD_HEADER_COLOR);
        y = TABLE_TOP_Y;
        for (i = select->u.top; i < select->u.top + TABLE_ROWS; i++, y += TABLE_ROW_HEIGHT) {
            id = (rate = &rates[i])->character;
            text_printf(g_records_row_style, 1.0f, y);
            x = RANK_X;
            text_printf(g_records_string_fmt, x, RANK_COLOR, g_ranking_ordinals[i]);
            x = CHARACTER_X;
            text_printf(g_records_string_fmt, x, CHARACTER_COLOR, character[id].name);
            text_printf(g_records_scale_fmt, TABLE_TEXT_SCALE);
            x = VALUE_X;
            text_printf(g_records_rate_fmt, x, SC_COLOR_LIGHT_GREY, rate->value);
            v = wins[id][0];
            x = SECOND_VALUE_X;
            if (v < 0)
                v = 0;
            if (v > SC_RECORD_MAX)
                v = SC_RECORD_MAX;
            text_printf(g_records_count_fmt, x, NAME_COLOR, v);
            x = THIRD_VALUE_X;
            v = wins[id][1];
            if (v > SC_RECORD_MAX)
                v = SC_RECORD_MAX;
            text_printf(g_records_count_fmt, x, THIRD_VALUE_COLOR, v);
            line[0].y = line[1].y = y + TABLE_LINE_Y;
            if (i != select->u.top + TABLE_ROWS - 1)
                render_line_gradient(line, &line[1], LINE_COLOR_LEFT, LINE_COLOR_RIGHT,
                                     SC_BLEND_ALPHA, 2);
        }
        break;
    case 1:
        /* Character rates in versus play. */
        rates = g_character_stats[0] + 21;
        counts = records->count;
        x = RANK_X;
        text_printf(g_records_versus_header_fmt, x, y, RANK_HEADER_COLOR, CHARACTER_HEADER_COLOR,
                    SC_COLOR_GREY, SECOND_HEADER_COLOR, THIRD_HEADER_COLOR, FOURTH_HEADER_COLOR);
        for (y = TABLE_TOP_Y, i = select->u.top; i < select->u.top + TABLE_ROWS;
             i++, y += TABLE_ROW_HEIGHT) {
            id = rates[i].character;
            rate = &rates[i];
            text_printf(g_records_row_style, 1.0f, y);
            x = RANK_X;
            text_printf(g_records_string_fmt, x, RANK_COLOR, g_ranking_ordinals[i]);
            x = CHARACTER_X;
            text_printf(g_records_string_fmt, x, CHARACTER_COLOR, character[id].name);
            text_printf(g_records_scale_fmt, TABLE_TEXT_SCALE);
            x = VALUE_X;
            text_printf(g_records_rate_fmt, x, SC_COLOR_LIGHT_GREY, rate->value);
            v = counts[id][0];
            x = SECOND_VALUE_X;
            if (v > SC_RECORD_MAX)
                v = SC_RECORD_MAX;
            text_printf(g_records_count_fmt, x, NAME_COLOR, v);
            x = THIRD_VALUE_X;
            v = counts[id][1];
            if (v > SC_RECORD_MAX)
                v = SC_RECORD_MAX;
            text_printf(g_records_count_fmt, x, THIRD_VALUE_COLOR, v);
            v = (int)counts[id];
            if (0)
                ;
            else
                v = ((unsigned short *)v)[2]; /* SHC regalloc barrier */
            x = FOURTH_VALUE_X;
            if (v > SC_RECORD_MAX)
                v = SC_RECORD_MAX;
            text_printf(g_records_count_fmt, x, FOURTH_VALUE_COLOR, v);
            line[0].y = line[1].y = y + TABLE_LINE_Y;
            if (i != select->u.top + TABLE_ROWS - 1)
                render_line_gradient(line, &line[1], LINE_COLOR_LEFT, LINE_COLOR_RIGHT,
                                     SC_BLEND_ALPHA, 2);
        }
        break;
    case 2:
        /* Arcade clear times. */
        list = records->arcade;
        x = RANK_X;
        text_printf(&g_records_time_header_fmt, x, y, RANK_HEADER_COLOR, CHARACTER_HEADER_COLOR,
                    SC_COLOR_GREY, SECOND_HEADER_COLOR);
        for (i = select->u.top, y = TABLE_TOP_Y; i < select->u.top + TABLE_ROWS;
             i++, y += TABLE_ROW_HEIGHT) {
            record = &list[i];
            id = record->character;
            text_printf(g_records_row_style, 1.0f, y);
            x = RANK_X;
            text_printf(g_records_string_fmt, x, RANK_COLOR, g_ranking_ordinals[i]);
            x = CHARACTER_X;
            text_printf(g_records_string_fmt, x, CHARACTER_COLOR, character[id].name);
            text_printf(g_records_scale_fmt, TABLE_TEXT_SCALE);
            math_split_time(&time, record->value);
            minute = time.minute;
            x = VALUE_X;
            if (minute > MAX_MINUTES) {
                minute = MAX_MINUTES;
                second = MAX_SECONDS;
                hundredth = MAX_HUNDREDTHS;
            } else {
                second = time.second;
                hundredth = time.hundredth;
            }
            text_printf(g_records_time_fmt, x, SC_COLOR_LIGHT_GREY, minute, second, hundredth);
            x = NAME_X;
            text_printf(g_records_string_fmt, x, NAME_COLOR, list[i].name);
            line[0].y = line[1].y = y + TABLE_LINE_Y;
            if (i != select->u.top + TABLE_ROWS - 1)
                render_line_gradient(line, &line[1], LINE_COLOR_LEFT, LINE_COLOR_RIGHT,
                                     SC_BLEND_ALPHA, 2);
        }
        break;
    case 3:
        /* Time attack times. */
        list = records->attack;
        x = RANK_X;
        text_printf(&g_records_time_header_fmt, x, y, RANK_HEADER_COLOR, CHARACTER_HEADER_COLOR,
                    SC_COLOR_GREY, SECOND_HEADER_COLOR);
        for (i = select->u.top, y = TABLE_TOP_Y; i < select->u.top + TABLE_ROWS;
             i++, y += TABLE_ROW_HEIGHT) {
            record = &list[i];
            id = record->character;
            text_printf(g_records_row_style, 1.0f, y);
            x = RANK_X;
            if (0)
                i = 0; /* SHC regalloc barrier */
            text_printf(g_records_string_fmt, x, RANK_COLOR, g_ranking_ordinals[i]);
            x = CHARACTER_X;
            text_printf(g_records_string_fmt, x, CHARACTER_COLOR, character[id].name);
            text_printf(g_records_scale_fmt, TABLE_TEXT_SCALE);
            math_split_time(&time, record->value);
            minute = time.minute;
            x = VALUE_X;
            if (minute > MAX_MINUTES) {
                minute = MAX_MINUTES;
                second = MAX_SECONDS;
                hundredth = MAX_HUNDREDTHS;
            } else {
                second = time.second;
                hundredth = time.hundredth;
            }
            text_printf(g_records_time_fmt, x, SC_COLOR_LIGHT_GREY, minute, second, hundredth);
            x = NAME_X;
            text_printf(g_records_string_fmt, x, NAME_COLOR, list[i].name);
            line[0].y = line[1].y = y + TABLE_LINE_Y;
            if (i != select->u.top + TABLE_ROWS - 1)
                render_line_gradient(line, &line[1], LINE_COLOR_LEFT, LINE_COLOR_RIGHT,
                                     SC_BLEND_ALPHA, 2);
        }
        break;
    case 4:
        /* Survival win streaks. */
        list = records->streak;
        x = RANK_X;
        text_printf(&g_records_wins_header_fmt, x, y, RANK_HEADER_COLOR, CHARACTER_HEADER_COLOR,
                    SC_COLOR_GREY, SECOND_HEADER_COLOR);
        for (i = select->u.top, y = TABLE_TOP_Y; i < select->u.top + TABLE_ROWS;
             i++, y += TABLE_ROW_HEIGHT) {
            record = &list[i];
            id = record->character;
            text_printf(g_records_row_style, 1.0f, y);
            x = RANK_X;
            text_printf(g_records_string_fmt, x, RANK_COLOR, g_ranking_ordinals[i]);
            x = CHARACTER_X;
            text_printf(g_records_string_fmt, x, CHARACTER_COLOR, character[id].name);
            text_printf(g_records_scale_fmt, TABLE_TEXT_SCALE);
            v = record->value;
            x = VALUE_X;
            if (v > SC_RECORD_MAX)
                v = SC_RECORD_MAX;
            text_printf(g_records_wins_fmt, x, SC_COLOR_LIGHT_GREY, v);
            x = NAME_X;
            text_printf(g_records_string_fmt, x, NAME_COLOR, list[i].name);
            line[0].y = line[1].y = y + TABLE_LINE_Y;
            if (i != select->u.top + TABLE_ROWS - 1)
                render_line_gradient(line, &line[1], LINE_COLOR_LEFT, LINE_COLOR_RIGHT,
                                     SC_BLEND_ALPHA, 2);
        }
        break;
    case 5:
        /* Extra survival win streaks. */
        list = records->total;
        x = RANK_X;
        text_printf(&g_records_wins_header_fmt, x, y, RANK_HEADER_COLOR, CHARACTER_HEADER_COLOR,
                    SC_COLOR_GREY, SECOND_HEADER_COLOR);
        for (i = select->u.top, y = TABLE_TOP_Y; i < select->u.top + TABLE_ROWS;
             i++, y += TABLE_ROW_HEIGHT) {
            record = &list[i];
            id = record->character;
            text_printf(g_records_row_style, 1.0f, y);
            x = RANK_X;
            text_printf(g_records_string_fmt, x, RANK_COLOR, g_ranking_ordinals[i]);
            x = CHARACTER_X;
            text_printf(g_records_string_fmt, x, CHARACTER_COLOR, character[id].name);
            text_printf(g_records_scale_fmt, TABLE_TEXT_SCALE);
            v = record->value;
            x = VALUE_X;
            if (v > SC_RECORD_MAX)
                v = SC_RECORD_MAX;
            text_printf(g_records_wins_fmt, x, SC_COLOR_LIGHT_GREY, v);
            x = NAME_X;
            text_printf(g_records_string_fmt, x, NAME_COLOR, list[i].name);
            line[0].y = line[1].y = y + TABLE_LINE_Y;
            if (i != select->u.top + TABLE_ROWS - 1)
                render_line_gradient(line, &line[1], LINE_COLOR_LEFT, LINE_COLOR_RIGHT,
                                     SC_BLEND_ALPHA, 2);
        }
        if (0)
            ; /* SHC regalloc barrier */
        break;
    }
    text_printf_centered(SC_SCREEN_CENTER_X, y + 16.0f, g_records_exit_text, EXIT_TEXT_COLOR);
    option_set_help(page + FIRST_HELP_TEXT, SC_COLOR_WHITE);
    return result;
}

typedef union {
    struct {
        unsigned char blue, green, red, alpha;
    } part;
    unsigned int word;
} Color;

/* Draw the arrows around a list; the ones being pressed flash. */
void menu_draw_arrows(float x, float y, float z, float width, float height, float gap,
                      unsigned int buttons, unsigned int flags, unsigned int color)
{
    float sine;
    float cosine;
    Color pulse;
    Color offset[4];
    Color lit_colors[4];
    Point point[4];
    register Color *first;
    Color *second;
    float glow;
    float tip;
    register Color *lit;
    register Point *corner;
    register Color *shade;
    float edge;
    register float level;
    unsigned char full;

    width = width * 0.5f;
    height = height * 0.5f;
    lit = lit_colors;
    level = 224.0f;
    shade = &pulse;
    _builtin_fsca(g_system_tick << 10, &sine, &cosine);
    glow = sine < 0.0f ? -sine : sine;
    full = 224;
    level *= glow;
    shade->part.alpha = level;
    shade->part.blue = shade->part.green = shade->part.red = full;
    lit[0] = lit[1] = lit[2] = lit[3] = *shade;
    shade->word = color;
    level = shade->part.alpha;
    level *= glow;
    shade->part.alpha = level;
    lit[4] = lit[5] = lit[6] = lit[7] = *shade;
    corner = point;
    corner[0].z = corner[1].z = corner[2].z = corner[3].z = z;
    tip = width + gap;
    if (buttons & SC_PAD_UP)
        first = lit;
    else
        first = lit + 4;
    if (buttons & SC_PAD_DOWN)
        second = lit;
    else
        second = lit + 4;
    corner[0].x = x - height;
    edge = y + width;
    corner[0].y = edge;
    corner[1].x = x + height;
    corner[1].y = edge;
    corner[2].x = x;
    corner[2].y = y + tip;
    if (flags & 1)
        render_fill_polygon(3, corner, second, SC_LIST_TRANSLUCENT, SC_BLEND_ALPHA);
    if (0)
        render_fill_polygon(3, corner, first, 2, 0); /* SHC regalloc barrier */
    flags >>= 1;
    edge = y - width;
    corner[0].y = edge;
    corner[1].y = edge;
    corner[2].y = y - tip;
    if (flags & 1)
        render_fill_polygon(3, corner, first, SC_LIST_TRANSLUCENT, SC_BLEND_ALPHA);
    flags >>= 1;
    if (buttons & SC_PAD_LEFT)
        first = lit;
    else
        first = lit + 4;
    if (buttons & SC_PAD_RIGHT)
        second = lit;
    else
        second = lit + 4;
    corner[0].y = y - height;
    edge = x + width;
    corner[0].x = edge;
    corner[1].y = y + height;
    corner[1].x = edge;
    corner[2].y = y;
    corner[2].x = x + tip;
    if (flags & 1)
        render_fill_polygon(3, corner, second, SC_LIST_TRANSLUCENT, SC_BLEND_ALPHA);
    flags >>= 1;
    edge = x - width;
    corner[0].x = edge;
    corner[1].x = edge;
    corner[2].x = x - tip;
    if (flags & 1)
        render_fill_polygon(3, corner, first, SC_LIST_TRANSLUCENT, SC_BLEND_ALPHA);
}

/* Transform two channels at once and separate their spectra. */
void sound_test_analyze_samples(short *first, short *second, int count)
{
    int half;
    int i;
    float *left;
    float *right;
    float *x;
    float *y;

    x = g_fft_work->x;
    y = g_fft_work->y;
    left = g_fft_work->left;
    right = g_fft_work->right;
    if (0)
        second[0] = 0; /* SHC regalloc barrier */
    if (0)
        second++; /* SHC regalloc barrier */
    for (i = 0; i < count; i++) {
        if (0)
            ; /* SHC regalloc barrier */
        x[i] = first[i];
        y[i] = second[i];
    }
    fft_transform(count, x, y);
    left[0] = x[0];
    right[0] = y[0];
    if (0)
        left[0] = 3.0f; /* SHC regalloc barrier */
    half = count / 2;
    *&left[half] = x[half];
    right[half] = y[half];
    i = 1;
    if (0)
        *(int *)left = i; /* SHC regalloc barrier */
    while (i < half) {
        left[i] = (x[count - i] + x[i]) / 2.0f;
        left[half + i] = (y[i] - y[count - i]) / 2.0f;
        right[i] = (y[i] + y[count - i]) / 2.0f;
        right[half + i] = (x[count - i] - x[i]) / 2.0f;
        i++;
    }
}

/* The sine table for `n` points. */
void fft_make_sine_table(int count, float *sintbl)
{
    int i, half, quarter, eighth;
    float cosine, sine, cos_step, sin_step, factor;

    half = count / 2;
    quarter = count / 4;
    eighth = count / 8;
    factor = sinf(PI / count);
    cos_step = 2.0f * factor * factor;
    sin_step = sqrtf(cos_step * (2.0f - cos_step));
    factor = 2.0f * cos_step;
    cosine = sintbl[quarter] = 1.0f;
    sine = sintbl[0] = 0.0f;
    for (i = 1; i < eighth; i++) {
        cosine -= cos_step;
        cos_step += factor * cosine;
        sine += sin_step;
        sin_step -= factor * sine;
        sintbl[i] = sine;
        sintbl[quarter - i] = cosine;
    }
    if (eighth != 0)
        sintbl[eighth] = sqrtf(0.5f);
    for (i = 0; i < quarter; i++)
        sintbl[half - i] = sintbl[i];
    for (i = 0; i < half + quarter; i++)
        sintbl[i + half] = -sintbl[i];
}

/* The numbers below `count` in bit-reversed order. */
void fft_make_bit_reversal(int count, int *out)
{
    int half = count / 2;
    int i;
    int value;
    int step;

    i = value = 0;
    for (;;) {
        out[i] = value;
        i++;
        if (i >= count)
            return;
        for (step = half; step <= value; step /= 2)
            value -= step;
        value += step;
    }
}

/* Fast Fourier transform; the inverse for negative `n`. */
int fft_transform(int count, float *x, float *y)
{
    int i, j, span, partner, table_index, table_step, next_span, quarter, inverse;
    float held, sine, cosine, dx, dy;
    Table *table;

    table = g_fft_work;
    g_fft_bit_reverse_order = table->order;
    g_fft_sine_table = table->sine;
    if (count < 0) {
        count = -count;
        inverse = 1;
    } else
        inverse = 0;
    quarter = count / 4;
    for (i = 0; i < count; i++) {
        j = g_fft_bit_reverse_order[i];
        if (i < j) {
            held = x[i];
            x[i] = x[j];
            x[j] = held;
            held = y[i];
            y[i] = y[j];
            y[j] = held;
        }
    }
    for (span = 1; span < count; span = next_span) {
        table_index = 0;
        next_span = span + span;
        table_step = count / next_span;
        for (j = 0; j < span; j++) {
            cosine = g_fft_sine_table[table_index + quarter];
            if (inverse)
                sine = -g_fft_sine_table[table_index];
            else
                sine = g_fft_sine_table[table_index];
            for (i = j; i < count; i += next_span) {
                partner = i + span;
                dx = sine * y[partner] + cosine * x[partner];
                dy = cosine * y[partner] - sine * x[partner];
                x[partner] = x[i] - dx;
                x[i] += dx;
                y[partner] = y[i] - dy;
                y[i] += dy;
            }
            table_index += table_step;
        }
    }
    if (!inverse) {
        for (i = 0; i < count; i++) {
            x[i] /= count;
            y[i] /= count;
        }
    }
    return 0;
}

/* Draw a sprite about a point. */
void menu_draw_sprite(Sprite *sprite, float x, float y, float z, float width, float height)
{
    unsigned int *list;
    Quad *quad;
    unsigned int word;

    width /= 2.0f;
    height /= 2.0f;
    list = (unsigned int *)(g_vertex_buffer_desc + 8);
    QACR0 = (QACR1 = *list >> 24);
    quad = (Quad *)((*list & QUEUE_OFFSET) | STORE_QUEUE);
    quad = (Quad *)menu_submit_sprite_header((unsigned int *)quad, (unsigned char *)sprite, -1,
                                             0xFFFFFFFF, SC_BLEND_ALPHA);
    quad->parameter = SC_TA_VERTEX_END;
    quad->az = quad->bz = quad->cz = z;
    quad->ax = quad->dx = x - width;
    quad->bx = quad->cx = x + width;
    quad->ay = quad->by = y - height;
    prefetch(quad);
    quad->cy = quad->dy = y + height;
    quad->uv[0] = sprite->uv[0];
    quad->uv[1] = sprite->uv[1];
    quad->uv[2] = sprite->uv[3];
    prefetch((char *)quad + SC_CACHE_LINE);
    quad++;
    word = QUEUE_AREA;
    word &= *list;
    word |= (unsigned int)quad & QUEUE_OFFSET;
    *list = word;
}

/* Start a textured rectangle. */
unsigned int *menu_submit_sprite_header(unsigned int *out, unsigned char *sprite, int palette,
                                        unsigned int color, unsigned int mode)
{
    int texture_index = sprite[0];
    PlayerTexture *texture = &g_texture_table[texture_index];

    if (palette == -1)
        palette = sprite[1];
    out[0] = SPRITE_COMMAND;
    out[1] = SPRITE_ISP;
    out[2] = mode | 0x91A0DB;
    out[3] = ((texture->address >> 3) & SC_TCW_ADDRESS) | (palette << 21) | texture->format;
    out[4] = color;
    out[5] = 0;
    prefetch(out);
    out += CONTROL_WORDS;
    return out;
}
