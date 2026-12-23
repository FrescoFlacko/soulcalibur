/* @unit 8c0bea40-8c0c0360 @fill NOP:00 -round=zero -speed */
#include <machine.h>
#include <umachine.h>

typedef struct { int count, page, limit; union { int top; struct { int top : 32; } bits; } u; } Select;
typedef struct { unsigned short held, pressed, unk_04, repeat; } Buttons;
typedef struct { int unk_00; char *name; int unk_08[25]; } Character;
typedef struct { float x, y, z; int unk_0C; } Point;
typedef struct { int character; float value; } Rate;

typedef struct {
    int value;
    unsigned char character;
    unsigned char unk_05;
    char name[6];
} Record;

typedef struct {
    Record arcade[22];              /* 0x000 */
    Record unk_108[22];
    Record attack[22];              /* 0x210 */
    Record streak[22];              /* 0x318 */
    Record total[22];               /* 0x420 */
    unsigned short count[22][4];    /* 0x528 */
    short win[83][2];               /* 0x5D8 */
} Records;

typedef struct { short unk_00[2]; short minute, second, hundredth, unk_0A; } Time;

typedef struct {
    float left[0x800];
    float right[0x800];             /* 0x2000 */
    float x[0x800];                 /* 0x4000 */
    float y[0x800];                 /* 0x6000 */
    float sine[0x800];              /* 0x8000 */
    int order[1];                   /* 0xA000 */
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
extern char g_option_value_fmt[], g_option_small_scale_style[], g_records_text_style[], g_records_play_time_fmt[], g_records_page_number_fmt[], g_records_title_style[], g_records_usage_header_fmt[];
extern char g_records_row_style[], g_records_string_fmt[], g_records_scale_fmt[], g_records_rate_fmt[], g_records_count_fmt[], g_records_versus_header_fmt[];
extern char g_records_time_header_fmt, g_records_time_fmt[], g_records_wins_header_fmt, g_records_wins_fmt[], g_records_exit_text[];

int records_select_page(int row);
extern void sound_play_se(int kind, int number, int pitch, int player);
extern void text_reset(void);
extern void text_printf(char *fmt, ...);
extern unsigned int save_get_play_time(void);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void menu_draw_pulse_panel(float x, float y, float z, float w, float h, unsigned int color);
extern void render_line_gradient(Point *from, Point *to, unsigned int c, unsigned int d, unsigned int e, int f);
extern void math_split_time(Time *time, int value);
extern void option_set_help(int text, unsigned int color);
extern void render_fill_polygon(int count, Point *point, void *color, int kind, unsigned int mode);
int fft_transform(int n, float *x, float *y);
void menu_draw_arrows(float x, float y, float z, float w, float h, float gap, unsigned int buttons, unsigned int flags, unsigned int color);

typedef struct { char unk_00[8]; char flags; } Entry;

extern Entry *g_records_survival_titles[];
extern char *input_get_button_layout(int port, int second, int layout);
extern void stats_build_use_rates(void);
extern void stats_build_win_rates(void);
extern int save_is_extra_mode_unlocked(int number);
extern int character_count_unlocked(void);

#define sqrtf(x) _builtin_sqrtf(x)
#define PI 3.14159265f

typedef struct { int unk_00[2]; unsigned int format; int unk_0C[4]; unsigned int address; int unk_20[8]; } PlayerTexture;

/* An untextured rectangle. */
typedef struct {
    unsigned int parameter;
    float ax, ay, az;
    float bx, by, bz;
    float cx, cy, cz;
    float dx, dy;
    int unk_30;
    unsigned int uv[3];             /* 0x34 */
} Quad;

typedef struct {
    unsigned char texture, palette;
    unsigned int uv[4];             /* 0x04 */
} Sprite;

extern float sinf(float angle);
extern int *g_fft_bit_reverse_order;
extern float *g_fft_sine_table;
extern char *g_vertex_buffer_desc;
extern PlayerTexture g_texture_table[];
unsigned int *menu_submit_sprite_header(unsigned int *out, unsigned char *sprite, int palette, unsigned int color, unsigned int mode);

#define SPLIT(q, n, by) { register unsigned int d = by; q = n / d; n -= q * d; }
#define INSIDE(v, lo, hi) ((v) < (lo) || (v) > (hi) ? 0 : 1)

/* Store a key set if it uses each of the buttons 1 to 4. */
int pad_config_store_keys(int side, int kind, char *keys)
{
    register int i;
    register char *p = keys;
    register int missing = 30;
    register char *out;
    register unsigned int bit;

    for (i = 0; i < 8; i++) {
        bit = ~(1 << (unsigned char)*p);
        p++;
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

    if (save_is_extra_mode_unlocked(5)) {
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
    register short (*wins)[2];
    register Record *list;
    register int zero = 0;
    register int v;
    register int i;
    register unsigned int minutes;
    int minus = -1;
    register float x;
    register Character *character;
    register Rate *rates;
    register int n;
    register unsigned int unit;
    register int dir;
    Time time;
    int second;
    int up;
    register int minute;
    register unsigned short (*counts)[4];
    register float y;
    register Point *line;
    int hundredth;
    unsigned int hours;
    register unsigned int frames;
    register Records *records;

    select = &g_records_select;
    repeat = g_system_pad_merged.repeat;
    if (g_system_pad_merged.pressed & 0x360)
        result = minus;
    else
        result = 0;
    if (repeat & 0x800)
        dir = minus;
    else if (repeat & 0x400)
        dir = 1;
    else
        dir = 0;
    page = select->page;
    if (dir) {
        page = records_select_page(page + dir);
        sound_play_se(3, 35, 0, 3);
    }
    if (repeat & 0x2000)
        dir = minus;
    else if (repeat & 0x1000)
        dir = 1;
    else
        dir = 0;
    limit = select->limit;
    top = select->u.top;
    if (dir) {
        top += dir;
        if (0) ; /* SHC regalloc barrier */
        if (top < 0)
            top = zero;
        else if (top > limit)
            top = limit;
        if (select->u.top != top) {
            select->u.top = top;
            sound_play_se(3, 36, 0, 4);
        }
    }
    top--;
    up = INSIDE(top, 0, limit);
    top += 2;
    down = INSIDE(top, 0, limit);
    down |= up << 1;
    if (0) ; /* SHC regalloc barrier */
    line = g_records_line_points;
    character = g_character_info_table;
    records = &g_save_records;
    text_reset();
    text_printf(g_records_text_style, 0.8f, 2);
    frames = save_get_play_time();
    if (frames > 0x80befbc4)
        frames = 0x80befbc4;
    unit = 60;
    frames /= unit;
    SPLIT(hours, frames, 3600);
    SPLIT(minutes, frames, 60);
    text_printf(g_records_play_time_fmt, 16.0f, 32.0f, 7, hours, minutes, frames);
    text_printf(g_records_page_number_fmt, 580.0f, 32.0f, 7, page + 1, select->count + 1);
    text_printf(g_records_title_style, 1.1f);
    text_printf_centered(320.0f, 96.0f, g_option_value_fmt, 0xffe0c000, g_records_page_titles[page]);
    y = 128.0f;
    text_printf(g_option_small_scale_style, 1.0f);
    menu_draw_pulse_panel(32.0f, 152.0f, 1.0f / 0.00064f, 576.0f, 208.0f, 0xa0008080);
    menu_draw_arrows(320.0f, 256.0f, 1.0f / 0.00062f, 200.0f, 64.0f, 10.0f, repeat, down, 0xe0e00000);
    menu_draw_arrows(320.0f, 240.0f, 1.0f / 0.00062f, 600.0f, 64.0f, 16.0f, repeat, 12, 0xe0e0e000);
    switch (page) {
        case 0:
            rates = g_character_stats[0];
            wins = records->win;
            x = 40.0f;
            text_printf(g_records_usage_header_fmt, x, y, 0xffff7709, 0xff1bcf92, 0xffd0d0d0, 0xff245ef4, 0xffe81756);
            y = 160.0f;
            for (i = select->u.top; i < select->u.top + 10; i++, y += 20.0f) {
                n = (rate = &rates[i])->character;
                text_printf(g_records_row_style, 1.0f, y);
                x = 40.0f;
                text_printf(g_records_string_fmt, x, 0xffff9535, g_ranking_ordinals[i]);
                x = 128.0f;
                text_printf(g_records_string_fmt, x, 0xff31eeb0, character[n].name);
                text_printf(g_records_scale_fmt, 0.8f);
                x = 306.0f;
                text_printf(g_records_rate_fmt, x, 0xffe0e0e0, rate->value);
                v = wins[n][0];
                x = 404.0f;
                if (v < 0)
                    v = 0;
                if (v > 9999)
                    v = 9999;
                text_printf(g_records_count_fmt, x, 0xff85cefa, v);
                x = 474.0f;
                v = wins[n][1];
                if (v > 9999)
                    v = 9999;
                text_printf(g_records_count_fmt, x, 0xfff59eb9, v);
                line[0].y = line[1].y = y + 16.0f;
                if (i != select->u.top + 9)
                    render_line_gradient(line, &line[1], 0xc0f08080, 0xc08080f0, 0x94000000, 2);
            }
            break;
        case 1:
            rates = g_character_stats[0] + 21;
            counts = records->count;
            x = 40.0f;
            text_printf(g_records_versus_header_fmt, x, y, 0xffff7709, 0xff1bcf92, 0xffd0d0d0, 0xff245ef4, 0xffe81756, 0xffece114);
            for (y = 160.0f, i = select->u.top; i < select->u.top + 10; i++, y += 20.0f) {
                n = rates[i].character;
                rate = &rates[i];
                text_printf(g_records_row_style, 1.0f, y);
                x = 40.0f;
                text_printf(g_records_string_fmt, x, 0xffff9535, g_ranking_ordinals[i]);
                x = 128.0f;
                text_printf(g_records_string_fmt, x, 0xff31eeb0, character[n].name);
                text_printf(g_records_scale_fmt, 0.8f);
                x = 306.0f;
                text_printf(g_records_rate_fmt, x, 0xffe0e0e0, rate->value);
                v = counts[n][0];
                x = 404.0f;
                if (v > 9999)
                    v = 9999;
                text_printf(g_records_count_fmt, x, 0xff85cefa, v);
                x = 474.0f;
                v = counts[n][1];
                if (v > 9999)
                    v = 9999;
                text_printf(g_records_count_fmt, x, 0xfff59eb9, v);
                v = (int)counts[n];
                if (0) ; else v = ((unsigned short *)v)[2]; /* SHC regalloc barrier */
                x = 544.0f;
                if (v > 9999)
                    v = 9999;
                text_printf(g_records_count_fmt, x, 0xfff5f392, v);
                line[0].y = line[1].y = y + 16.0f;
                if (i != select->u.top + 9)
                    render_line_gradient(line, &line[1], 0xc0f08080, 0xc08080f0, 0x94000000, 2);
            }
            break;
        case 2:
            list = records->arcade;
            x = 40.0f;
            text_printf(&g_records_time_header_fmt, x, y, 0xffff7709, 0xff1bcf92, 0xffd0d0d0, 0xff245ef4);
            for (i = select->u.top, y = 160.0f; i < select->u.top + 10; i++, y += 20.0f) {
                record = &list[i];
                n = record->character;
                text_printf(g_records_row_style, 1.0f, y);
                x = 40.0f;
                text_printf(g_records_string_fmt, x, 0xffff9535, g_ranking_ordinals[i]);
                x = 128.0f;
                text_printf(g_records_string_fmt, x, 0xff31eeb0, character[n].name);
                text_printf(g_records_scale_fmt, 0.8f);
                math_split_time(&time, record->value);
                minute = time.minute;
                x = 306.0f;
                if (minute > 99) {
                    minute = 99;
                    second = 59;
                    hundredth = 99;
                } else {
                    second = time.second;
                    hundredth = time.hundredth;
                }
                text_printf(g_records_time_fmt, x, 0xffe0e0e0, minute, second, hundredth);
                x = 460.0f;
                text_printf(g_records_string_fmt, x, 0xff85cefa, list[i].name);
                line[0].y = line[1].y = y + 16.0f;
                if (i != select->u.top + 9)
                    render_line_gradient(line, &line[1], 0xc0f08080, 0xc08080f0, 0x94000000, 2);
            }
            break;
        case 3:
            list = records->attack;
            x = 40.0f;
            text_printf(&g_records_time_header_fmt, x, y, 0xffff7709, 0xff1bcf92, 0xffd0d0d0, 0xff245ef4);
            for (i = select->u.top, y = 160.0f; i < select->u.top + 10; i++, y += 20.0f) {
                record = &list[i];
                n = record->character;
                text_printf(g_records_row_style, 1.0f, y);
                x = 40.0f;
                if (0) i = 0; /* SHC regalloc barrier */
                text_printf(g_records_string_fmt, x, 0xffff9535, g_ranking_ordinals[i]);
                x = 128.0f;
                text_printf(g_records_string_fmt, x, 0xff31eeb0, character[n].name);
                text_printf(g_records_scale_fmt, 0.8f);
                math_split_time(&time, record->value);
                minute = time.minute;
                x = 306.0f;
                if (minute > 99) {
                    minute = 99;
                    second = 59;
                    hundredth = 99;
                } else {
                    second = time.second;
                    hundredth = time.hundredth;
                }
                text_printf(g_records_time_fmt, x, 0xffe0e0e0, minute, second, hundredth);
                x = 460.0f;
                text_printf(g_records_string_fmt, x, 0xff85cefa, list[i].name);
                line[0].y = line[1].y = y + 16.0f;
                if (i != select->u.top + 9)
                    render_line_gradient(line, &line[1], 0xc0f08080, 0xc08080f0, 0x94000000, 2);
            }
            break;
        case 4:
            list = records->streak;
            x = 40.0f;
            text_printf(&g_records_wins_header_fmt, x, y, 0xffff7709, 0xff1bcf92, 0xffd0d0d0, 0xff245ef4);
            for (i = select->u.top, y = 160.0f; i < select->u.top + 10; i++, y += 20.0f) {
                record = &list[i];
                n = record->character;
                text_printf(g_records_row_style, 1.0f, y);
                x = 40.0f;
                text_printf(g_records_string_fmt, x, 0xffff9535, g_ranking_ordinals[i]);
                x = 128.0f;
                text_printf(g_records_string_fmt, x, 0xff31eeb0, character[n].name);
                text_printf(g_records_scale_fmt, 0.8f);
                v = record->value;
                x = 306.0f;
                if (v > 9999)
                    v = 9999;
                text_printf(g_records_wins_fmt, x, 0xffe0e0e0, v);
                x = 460.0f;
                text_printf(g_records_string_fmt, x, 0xff85cefa, list[i].name);
                line[0].y = line[1].y = y + 16.0f;
                if (i != select->u.top + 9)
                    render_line_gradient(line, &line[1], 0xc0f08080, 0xc08080f0, 0x94000000, 2);
            }
            break;
        case 5:
            list = records->total;
            x = 40.0f;
            text_printf(&g_records_wins_header_fmt, x, y, 0xffff7709, 0xff1bcf92, 0xffd0d0d0, 0xff245ef4);
            for (i = select->u.top, y = 160.0f; i < select->u.top + 10; i++, y += 20.0f) {
                record = &list[i];
                n = record->character;
                text_printf(g_records_row_style, 1.0f, y);
                x = 40.0f;
                text_printf(g_records_string_fmt, x, 0xffff9535, g_ranking_ordinals[i]);
                x = 128.0f;
                text_printf(g_records_string_fmt, x, 0xff31eeb0, character[n].name);
                text_printf(g_records_scale_fmt, 0.8f);
                v = record->value;
                x = 306.0f;
                if (v > 9999)
                    v = 9999;
                text_printf(g_records_wins_fmt, x, 0xffe0e0e0, v);
                x = 460.0f;
                text_printf(g_records_string_fmt, x, 0xff85cefa, list[i].name);
                line[0].y = line[1].y = y + 16.0f;
                if (i != select->u.top + 9)
                    render_line_gradient(line, &line[1], 0xc0f08080, 0xc08080f0, 0x94000000, 2);
            }
            if (0) ; /* SHC regalloc barrier */
            break;
    }
    text_printf_centered(320.0f, y + 16.0f, g_records_exit_text, 0xff7070e0);
    option_set_help(page + 53, 0xffe8e8e8);
    return result;
}

typedef union { struct { unsigned char blue, green, red, alpha; } part; unsigned int word; } Color;

/* Draw the arrows around a list; the ones being pressed flash. */
void menu_draw_arrows(float x, float y, float z, float w, float h, float gap, unsigned int buttons, unsigned int flags, unsigned int color)
{
    float sine;
    float cosine;
    Color c;
    Color off[4];
    Color on[4];
    Point point[4];
    register Color *first;
    Color *second;
    float glow;
    float tip;
    register Color *lit;
    register Point *p;
    register Color *q;
    float a;
    register float level;
    unsigned char full;

    w = w * 0.5f;
    h = h * 0.5f;
    lit = on;
    level = 224.0f;
    q = &c;
    _builtin_fsca(g_system_tick << 10, &sine, &cosine);
    glow = sine < 0.0f ? -sine : sine;
    full = 224;
    level *= glow;
    q->part.alpha = level;
    q->part.blue = q->part.green = q->part.red = full;
    lit[0] = lit[1] = lit[2] = lit[3] = *q;
    q->word = color;
    level = q->part.alpha;
    level *= glow;
    q->part.alpha = level;
    lit[4] = lit[5] = lit[6] = lit[7] = *q;
    p = point;
    p[0].z = p[1].z = p[2].z = p[3].z = z;
    tip = w + gap;
    if (buttons & 0x2000)
        first = lit;
    else
        first = lit + 4;
    if (buttons & 0x1000)
        second = lit;
    else
        second = lit + 4;
    p[0].x = x - h;
    a = y + w;
    p[0].y = a;
    p[1].x = x + h;
    p[1].y = a;
    p[2].x = x;
    p[2].y = y + tip;
    if (flags & 1)
        render_fill_polygon(3, p, second, 2, 0x94000000);
    if (0) render_fill_polygon(3, p, first, 2, 0); /* SHC regalloc barrier */
    flags >>= 1;
    a = y - w;
    p[0].y = a;
    p[1].y = a;
    p[2].y = y - tip;
    if (flags & 1)
        render_fill_polygon(3, p, first, 2, 0x94000000);
    flags >>= 1;
    if (buttons & 0x800)
        first = lit;
    else
        first = lit + 4;
    if (buttons & 0x400)
        second = lit;
    else
        second = lit + 4;
    p[0].y = y - h;
    a = x + w;
    p[0].x = a;
    p[1].y = y + h;
    p[1].x = a;
    p[2].y = y;
    p[2].x = x + tip;
    if (flags & 1)
        render_fill_polygon(3, p, second, 2, 0x94000000);
    flags >>= 1;
    a = x - w;
    p[0].x = a;
    p[1].x = a;
    p[2].x = x - tip;
    if (flags & 1)
        render_fill_polygon(3, p, first, 2, 0x94000000);
}

/* Transform two channels at once and separate their spectra. */
void sound_test_analyze_samples(short *first, short *second, int n)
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
    if (0) second[0] = 0; /* SHC regalloc barrier */
    if (0) second++;
    for (i = 0; i < n; i++) {
        if (0) ; /* SHC regalloc barrier */
        x[i] = first[i];
        y[i] = second[i];
    }
    fft_transform(n, x, y);
    left[0] = x[0];
    right[0] = y[0];
    if (0) left[0] = 3.0f; /* SHC regalloc barrier */
    half = n / 2;
    *&left[half] = x[half];
    right[half] = y[half];
    i = 1;
    if (0) *(int *)left = i; /* SHC regalloc barrier */
    while (i < half) {
        left[i] = (x[n - i] + x[i]) / 2.0f;
        left[half + i] = (y[i] - y[n - i]) / 2.0f;
        right[i] = (y[i] + y[n - i]) / 2.0f;
        right[half + i] = (x[n - i] - x[i]) / 2.0f;
        i++;
    }
}

/* The sine table for `n` points. */
void fft_make_sine_table(int n, float *sintbl)
{
    int i, n2, n4, n8;
    float c, s, dc, ds, t;

    n2 = n / 2;
    n4 = n / 4;
    n8 = n / 8;
    t = sinf(PI / n);
    dc = 2.0f * t * t;
    ds = sqrtf(dc * (2.0f - dc));
    t = 2.0f * dc;
    c = sintbl[n4] = 1.0f;
    s = sintbl[0] = 0.0f;
    for (i = 1; i < n8; i++) {
        c -= dc;
        dc += t * c;
        s += ds;
        ds -= t * s;
        sintbl[i] = s;
        sintbl[n4 - i] = c;
    }
    if (n8 != 0)
        sintbl[n8] = sqrtf(0.5f);
    for (i = 0; i < n4; i++)
        sintbl[n2 - i] = sintbl[i];
    for (i = 0; i < n2 + n4; i++)
        sintbl[i + n2] = -sintbl[i];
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
int fft_transform(int n, float *x, float *y)
{
    int i, j, k, ik, h, d, k2, n4, inverse;
    float t, s, c, dx, dy;
    Table *table;

    table = g_fft_work;
    g_fft_bit_reverse_order = table->order;
    g_fft_sine_table = table->sine;
    if (n < 0) {
        n = -n;
        inverse = 1;
    } else
        inverse = 0;
    n4 = n / 4;
    for (i = 0; i < n; i++) {
        j = g_fft_bit_reverse_order[i];
        if (i < j) {
            t = x[i];
            x[i] = x[j];
            x[j] = t;
            t = y[i];
            y[i] = y[j];
            y[j] = t;
        }
    }
    for (k = 1; k < n; k = k2) {
        h = 0;
        k2 = k + k;
        d = n / k2;
        for (j = 0; j < k; j++) {
            c = g_fft_sine_table[h + n4];
            if (inverse)
                s = -g_fft_sine_table[h];
            else
                s = g_fft_sine_table[h];
            for (i = j; i < n; i += k2) {
                ik = i + k;
                dx = s * y[ik] + c * x[ik];
                dy = c * y[ik] - s * x[ik];
                x[ik] = x[i] - dx;
                x[i] += dx;
                y[ik] = y[i] - dy;
                y[i] += dy;
            }
            h += d;
        }
    }
    if (!inverse) {
        for (i = 0; i < n; i++) {
            x[i] /= n;
            y[i] /= n;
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
    *((unsigned int *)0xFF000038) = (*((unsigned int *)0xFF00003C) = *list >> 24);
    quad = (Quad *)((*list & 0x3FFFFFF) | 0xE0000000);
    quad = (Quad *)menu_submit_sprite_header((unsigned int *)quad, (unsigned char *)sprite, -1, 0xFFFFFFFF, 0x94000000);
    quad->parameter = 0xF0000000;
    quad->az = quad->bz = quad->cz = z;
    quad->ax = quad->dx = x - width;
    quad->bx = quad->cx = x + width;
    quad->ay = quad->by = y - height;
    prefetch(quad);
    quad->cy = quad->dy = y + height;
    quad->uv[0] = sprite->uv[0];
    quad->uv[1] = sprite->uv[1];
    quad->uv[2] = sprite->uv[3];
    prefetch((char *)quad + 32);
    quad++;
    word = 0xFC000000;
    word &= *list;
    word |= (unsigned int)quad & 0x3FFFFFF;
    *list = word;
}

/* Start a textured rectangle. */
unsigned int *menu_submit_sprite_header(unsigned int *out, unsigned char *sprite, int palette, unsigned int color, unsigned int mode)
{
    int n = sprite[0];
    PlayerTexture *texture = &g_texture_table[n];

    if (palette == -1)
        palette = sprite[1];
    out[0] = 0xA0800009;
    out[1] = 0x8E400000;
    out[2] = mode | 0x91A0DB;
    out[3] = ((texture->address >> 3) & 0x1FFFFF) | (palette << 21) | texture->format;
    out[4] = color;
    out[5] = 0;
    prefetch(out);
    out += 8;
    return out;
}
