/* @unit 8c050840-8c051e40 @fill NOP:00 -round=zero -speed */
typedef struct { float x, y, z, w; } Vec4;
typedef struct { char unk_00[16]; unsigned short data[1]; } Img;
typedef struct { short count, unk_02, len[4]; int pic[4]; int text[1][18]; } Pics;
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
typedef struct { char pad_00[8]; unsigned format; char pad_0C[16]; unsigned addr; char pad_20[32]; } Tex;
typedef struct { float x, y, w, h, z; } Box;
typedef struct { unsigned short held, pressed, c, d; } Pad;
typedef struct { char unk_00[12]; Pad *pad; } Pads;
typedef struct { char unk_00[176]; int mode; char unk_B4[12]; int from; char unk_C4[40]; int lang; } Game;
typedef struct { char unk_0000[23600]; int disc; char unk_5C34[7238]; unsigned short pressed; } Main;
typedef struct { char unk_00[3]; char shadow; } Font;

#define prefetch(p) _builtin_prefetch(p)
#define QACR0 (*(unsigned *)0xff000038)
#define QACR1 (*(unsigned *)0xff00003c)

extern Show g_mode_work;
extern Game g_system;
extern int g_system_mode;
extern int g_ending_length;
extern unsigned *g_vertex_buffer_desc;
typedef struct { char unk_00[48]; Tex tex[1]; } TexTable;
extern TexTable g_scroll_plane;
extern Pad *g_match_pads;
extern int g_work_ram;
extern Main *g_main_player;
extern char k_fmt_epilogue_text_current[], k_fmt_epilogue_text_next[], k_fmt_staff_roll_text_setup[];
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
extern void title_draw_logo_sprite(float x, float y, float z, unsigned color, unsigned blend, float size);
extern float text_measure(char *fmt, ...);
extern float text_get_centered_x(float x, char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void render_fill_box(Box *, unsigned, int);
extern void render_line_wide(Vec4 *a, Vec4 *b, unsigned color, int mode, int n);
extern void render_line_gradient(Vec4 *a, Vec4 *b, unsigned, unsigned, int, int);
extern int text_printf(char *fmt, ...);
extern void mission_request_data_load(void);

/* Draws the logo as two strips, scaled about its centre. */
void ending_draw_logo(float x, float y, float z, int tex, unsigned color, float scale)
{
    float w;
    float h;
    int i;
    unsigned *sq;
    Header *p;
    unsigned filter;
    Sprite *s;

    if (0) s->x0 = x; /* SHC regalloc barrier */
    if (scale == 1.0f) filter = 0;
    else filter = 0x2000;
    x = x - scale * 100.0f;
    y = y - scale * 32.0f;
    if (0) p->color = color; /* SHC regalloc barrier */
    w = scale * 128.0f;
    h = scale * 64.0f;
    sq = g_vertex_buffer_desc + 2;
    QACR0 = QACR1 = *sq >> 24;
    p = (Header *)((*sq & 0x3ffffff) | 0xe0000000);
    for (i = 0; i < 2; i++) {
        p->pcw = 0xa2840009;
        p->isp = 0x82400000;
        p->tsp = filter | 0x949180e4;
        p->tcw = g_scroll_plane.tex[tex].addr >> 3 & 0x1fffff;
        p->color = color;
        p->offset = 0;
        prefetch(p);
        s = (Sprite *)++p;
        s->pcw = 0xf0000000;
        s->z0 = s->z1 = s->z2 = z;
        s->x0 = x + (float)i * w;
        s->y0 = y;
        s->x1 = x + (float)i * w + w;
        s->y1 = y;
        s->x2 = x + (float)i * w + w;
        s->y2 = y + h;
        s->x3 = x + (float)i * w;
        s->y3 = y + h;
        s->uv0 = render_pack_uv16(0.0f, (float)i * 64.0f / 128.0f);
        s->uv1 = render_pack_uv16(1.0f, (float)i * 64.0f / 128.0f);
        s->uv2 = render_pack_uv16(1.0f, (float)(i + 1) * 64.0f / 128.0f);
        prefetch(s);
        prefetch((char *)s + 32);
        p = (Header *)++s;
    }
    {
        register unsigned end = 0xfc000000;
        *sq = (*sq & end) | ((unsigned)s & 0x3ffffff);
    }
    if (0) file_queue_abort(&s, &sq); /* SHC regalloc barrier */
    if (0) s->x0 = z;
    if (0) s->pcw = 0xf0000000;
}

/* Reads the script: counts its lines and loads the pictures it names. */
void ending_load_script(void)
{
    int logo;

    Show *s = &g_mode_work;
    int *src;
    int *dst;
    int height;
    int gaps;
    int i;
    int k;
    unsigned uc;
    int n;
    int img;
    Pics *p;
    int base;
    char *t;
    int v;
    int u;
    s->phase = 0;
    s->tick = 0;
    s->fade = 0;
    s->pic = 0;
    if (g_system.mode == 36) g_ending_length = 2310;
    else g_ending_length = 2394;
    src = s->lines; dst = src; src++; base = (int)dst; dst++;
    gaps = 0; height = 0;
    while (*src) {
        u = *src++; u += (int)base; t = (char *)u; *dst++ = u;
        if (t[0] == '@') {
            switch (t[1]) {
            case 's':
                gaps++;
                break;
            case 'S':
                height = height + atol(t + 2) * 2;
                break;
            case '#':
                if (character_is_unlocked(atol(t + 2)) == 0) {
                    dst--;
                    continue;
                } else {
                    dst[-1] = (int)(t += 4);
                }
                break;
            }
        }
        height += 40;
    }
    *dst = 0;
    s->gap = (float)(13088 - height) / (float)gaps;
    scroll_reset();
    p = s->pics;
    n = p->count;
    s->step = (g_ending_length - 128) / 6;
    s->shown = 0;
    s->len[0] = p->len[0];
    s->len[1] = p->len[1];
    s->len[2] = p->len[2];
    s->len[3] = p->len[3];
    for (i = 0; i < n; i++)
    {
        img = p->pic[i]; img += (int)p;
        s->tex[i] = scroll_load_texture(640, 320, 2307, 0, (char *)(img + (int)((Img *)0)->data));
    }
    s->hold = (g_ending_length - 128) / 6;
    s->held = 0;
    s->line = 0;
    for (k = 0; k < 18; k++) {
        v = p->text[g_system.lang - 1][k];
        v += (int)p;
        p->text[g_system.lang - 1][k] = v;
    }
    img = (int)s->lines;
    img = (int)((int)img + *(int *)img); img = (int)((int)img + 32);
    s->logo = scroll_load_texture(128, 128, 256, 1, (char *)img);
    s->lines++;
    if (g_system.mode == 36) fade_start(7, 96);
    else fade_start(5, 96);
}

/* Tiles a picture over the screen.
   The `if (0)` lines make no code: they are matching aids that settle register choices. */
void ending_draw_picture(int n, float z, unsigned color)
{
    int tex;
    unsigned *sq;
    Header *p;
    float y;
    float x;
    float g;
    Sprite *s;

    tex = g_mode_work.tex[n];
    sq = g_vertex_buffer_desc + 2;
    QACR0 = QACR1 = *sq >> 24;
    p = (Header *)((*sq & 0x3ffffff) | 0xe0000000);
    if (0) tex++;
    if (0) tex++;
    for (y = 20.0f; y < 340.0f; y += 64.0f) {
        for (x = 0.0f; x < 640.0f; x += 64.0f) {
            p->pcw = 0xa2840009;
            p->isp = 0x82400000;
            p->tsp = 0x949180db;
            p->tcw = g_scroll_plane.tex[tex].addr >> 3 & 0x1fffff | 0x18000000;
            p->color = color;
            p->offset = 0;
            prefetch(p);
            s = (Sprite *)++p;
            s->pcw = 0xf0000000;
            s->z0 = s->z1 = s->z2 = z;
            s->x0 = x;
            s->y0 = y;
            s->x1 = x + 64.0f;
            s->y1 = y;
            s->x2 = x + 64.0f;
            s->y2 = y + 64.0f;
            s->x3 = x;
            s->y3 = y + 64.0f;
            s->uv0 = 0;
            s->uv1 = 0x3f800000;
            s->uv2 = 0x3f803f80;
            prefetch(s);
            prefetch((char *)s + 32);
            p = (Header *)++s;
            tex++;
        }
    }
    if (0) s->uv1 = 0xa2840009;
    if (0) s->uv1 = 0xa2840009;
    if (0) s->uv1 = 0xa2840009;
    if (0) s->uv1 = 0x949180db;
    if (0) s->uv1 = 0x949180db;
    if (0) s->uv1 = 0x949180db;
    if (0) s->uv1 = 0x1fffff;
    if (0) s->uv1 = 0x1fffff;
    if (0) s->uv1 = 0x82400000;
    {
        register unsigned end = 0xfc000000;
        *sq = (*sq & end) | ((unsigned)s & 0x3ffffff);
    }
}

/* The first part: pictures that fade into each other over three lines of text. */
int ending_epilogue_update(void)
{
    Show *s = &g_mode_work;
    int t = s->tick++;
    int pic;
    unsigned c3;
    int line;
    unsigned c;
    int next;
    int held;
    int i;
    unsigned a;
    int y;
    int hold;
    int n;
    int i1;
    int i2;
    int y1;
    register int y2;
    unsigned c1;
    register unsigned c2;
    unsigned b;
    register int b2;
    float f;
    register int q;

    /* SHC regalloc barrier */
    if (t >= 96 && g_mode_work.fade == 0) { if (0) s->fade = 0; if (g_match_pads->pressed & 0x8000) {
if (0) s->gap = (float)held;
        if (g_system.mode == 37 || g_system.mode == 63) {
            s->fade = 97;
        } else if (t < g_ending_length - 96) {
            s->fade = 1;
            fade_start(6, 96);
            bgm_fade_out(768);
        }
    } }
    pic = s->pic;
    if (pic + 1 < s->pics->count) {
        n = s->shown++;
        if (n > s->step * s->len[pic]) {
            c1 = (unsigned)((float)(n - s->step * s->len[pic]) * 3.984375f);
            if (c1 > 255) c1 = 255;
            { float z = 3.0f; ending_draw_picture(pic + 1, z, c1 << 24 | 0xffffff); }
        }
        if (n >= s->step * s->len[pic] + 64) {
            s->pic = ++pic;
            s->shown = 64;
        }
    }
    ending_draw_picture(pic, 2.0f, 0xffffffff);
    line = s->line;
    held = s->held++;
    text_set_font(4);
    hold = s->hold; next = line + 1;
    if (line < 6) {
        
        if (held <= hold) {
            a = (unsigned)((float)held * 232.0f / 64.0f);
            if (a > 232) a = 232;
            c = a << 16 | a << 8 | a | 0xff000000;
            y = 356;
            for (i = 0; i < 3; i++) {
                text_printf_centered(320.0f, (float)(356 + i * 32), k_fmt_epilogue_text_current, c, s->pics->text[g_system.lang - 1][line * 3 + i]);
            }
        } else {
            b = (unsigned)(-((float)(held - hold) * 232.0f / (s->hold, 64.0f)) + 232.0f);
            if (b > 232) b = 232;
            else if ((int)b < 0) b = 0;
if (0) held = (int)&((int *)held)[line * 3]; /* SHC regalloc barrier */
            c = b << 16 | b << 8 | b | 0xff000000;
            y1 = 356;
            for (i1 = 0; i1 < 3; i1++) {
                text_printf_centered(320.0f, (float)(356 + i1 * 32), k_fmt_epilogue_text_current, c, s->pics->text[g_system.lang - 1][line * 3 + i1]);
            }
            if (next < 6) {
                b = 232 - b;
                c = b << 16 | b << 8 | b | 0xff000000;
                y2 = 356;
                for (i = 0; i < 3; i++) {
                    text_printf_centered(320.0f, (float)(356 + i * 32), k_fmt_epilogue_text_next, c, s->pics->text[g_system.lang - 1][next * 3 + i]);
                }
            }
        }
    }
    if (held >= s->hold + 64) {
        s->line = next;
        s->held = 64;
    }
    if (t >= g_ending_length || g_mode_work.fade > 96) {
        if (g_system.mode != 37 && g_system.mode != 63 && t >= g_ending_length) {
            bgm_stop();
            file_queue_abort();
            if (g_system.from == 15) select_load_data_start(g_work_ram);
            else stage_load_start(stage_get_character_home(g_main_player->disc));
        }
        return 1;
    }
    if (0) ; /* SHC regalloc barrier */
    if (s->fade == 48) {
        
        bgm_stop();
        file_queue_abort();
        if (g_system.from == 15) select_load_data_start(g_work_ram);
        else stage_load_start(stage_get_character_home(g_main_player->disc));
    }
    if (s->fade > 0) s->fade++;
    return 0;
}

int ending_staff_roll_update(void)
{
    Show *s = &g_mode_work;
    int t = s->tick++;
    Box b;
    Vec4 v0;
    float sy;
    Vec4 v1;
    float ft;
    float w;
    float h;
    register float x;
    float g;
    int c;
    float y;
    int *text;
    float sx;
    float fy;
    char *p;
    float wide;
    float left;
    float fy5;
    float right;
    float fy31;
    float speed;
    float fy26;
    int color;
    int k;
    float scroll;

    if (t <= 0) {
        s->fade = 0;
        s->wipe = 0;
        if (0) sx = 0.0f; /* SHC regalloc barrier */
        s->scroll = 0.0f;
        bgm_stop();
        file_queue_abort();
    } else if (t == 1) {
        bgm_play(34);
    }
    c = 255 - t / 2 > 128 ? 255 - t / 2 : 128;
    { unsigned g = c << 16 | c << 8 | c | 0xff000000; ending_draw_picture(s->pics->count - 1, 2.0f, g); }
    
    if ((ft = (float)t, s->wipe == 0)) {
        w = 80.0f > ft * 640.0f / 512.0f / 2.0f ? ft * 640.0f / 512.0f / 2.0f : 80.0f;
        h = 64.0f > ft / 2.0f ? ft / 2.0f : 64.0f;
    } else {
        w = (float)(++s->wipe << 2) * 640.0f / 512.0f + 80.0f;
        h = (float)(s->wipe << 2) + 64.0f;
    }
    b.z = 4.0f;
    b.w = w / 4.0f;
    b.h = 480.0f;
    b.x = 0.0f;
    b.y = 0.0f;
if (0) s->x = left; /* SHC regalloc barrier */
    render_fill_box(&b, 0xff000000, 0);
    b.x = 640.0f - b.w;
    render_fill_box(&b, 0xff000000, 0);
    b.x = 0.0f;
    b.y = 20.0f;
    b.w = 640.0f;
    b.h = h / 4.0f;
    render_fill_box(&b, 0xff000000, 0);
    b.y = 440.0f - b.h;
    render_fill_box(&b, 0xff000000, 0);
    text_set_depth(5.0f);
    y = 84.0f;
    scroll = s->scroll;
    speed = t > 840 ? 2.0f : 0.0f;
    text = s->lines; s->side = 0;
    while ((p = (char *)*text++)) {
        sx = 1.0f; sy = 1.25f;
        fy = y - scroll;
        if (fy > 512.0f) break;
        if (*p == '@') {
            p++; color = 0xffe8e8e8; p++;
            switch (p[-1]) {
            case 's':
                y += s->gap;
                goto next;
            case 'S':
                y = y + (float)atol(p) * 2.0f;
                goto next;
            case 'L':
                if (fy >= -128.0f && fy <= 480.0f) {
                    ending_draw_logo(s->x, fy + 32.0f, 5.0f, s->logo, color, 1.5f);
                    ending_draw_logo(s->x + 5.0f, fy + 37.0f, 4.0f, s->logo, 0x80000000, 1.5f);
                }
                s->side ^= 1;
                goto next;
            case 'U':
                sy = 1.0f; p++;
                if (fy > -48.0f && fy < 512.0f) {
                    text_set_proportional(1);
                    wide = text_measure(p) + 32.0f;
                    left = text_get_centered_x(320.0f, p) - 16.0f;
                    v0.x = left; v0.y = fy26 = fy + 26.0f;
                    
                    v0.z = 5.0f;
                    v1.x = 320.0f;
                    v1.y = fy26;
if (0) { int q = s->side; s->side = q; } /* SHC regalloc barrier */
                    v1.z = 5.0f;
                    render_line_gradient(&v0, &v1, 0xff606060, color, 0, 2);
                    v0.x = 320.0f;
                    v0.y = fy26;
                    v0.z = 5.0f;
                    right = wide + left; v1.x = right;
                    v1.y = fy26;
                    v1.z = 5.0f;
                    render_line_gradient(&v0, &v1, color, 0xff606060, 0, 2);
                    v0.x = left + 5.0f;
                    v0.y = fy + 31.0f;
                    v0.z = 4.0f;
                    v1.x = right + 5.0f;
                    v1.y = fy + 31.0f;
                    v1.z = 4.0f;
                    render_line_wide(&v0, &v1, 0x80000000, 2, 2);
                }
                text_set_color(color);
                break;
            case 'E':
                title_draw_logo_sprite(320.0f, fy + 22.0f, 5.0f, color, 0x94000000, 1.0f);
                if (fy <= 220.0f) speed = 0.0f;
                goto next;
            case 'W':
                if (s->wipe == 0) s->wipe = 1;
                goto next;
            case 'C':
                switch (atol(p)) {
                case 0: text_set_color(color); break; case 1: color = 0xff00e8e8; text_set_color(color); break; case 2: color = 0xffe8e800; text_set_color(color); break;
                }
                p += 2;
                break;
            default:
                goto next;
            }
        }
        if (fy > -48.0f && fy < 512.0f) {
            text_set_depth(5.0f);
            text_set_proportional(1);
            text_printf(k_fmt_staff_roll_text_setup);
            g_text_state.shadow = 1;
            text_set_scale_xy(sx, sy);
            fy5 = fy + 5.0f;
            if (t > 640) {
                text_printf_centered(320.0f, fy, p, 120.0f, 410.0f);
                text_set_color(0x80000000);
                text_set_depth(4.0f);
                text_printf_centered(325.0f, fy5, p, 125.0f, 415.0f);
            } else {
                k = (int)((640.0f - ft) * 0.8f);
if (0) fy5 = 0.0f; /* SHC regalloc barrier */
                s->x = (float)(320 - k);
                if (s->side == 0) {
                    text_printf_centered((float)(k + 320), fy, p);
                    text_set_color(0x80000000);
                    text_set_depth(4.0f);
                    text_printf_centered((float)(k + 325), fy5, p);
                } else {
                    text_printf_centered(s->x, fy, p);
                    text_set_color(0x80000000);
                    text_set_depth(4.0f);
                    text_printf_centered(s->x + 5.0f, fy5, p);
                }
            }
            text_set_proportional(0);
            text_set_scale_xy(1.0f, 1.0f);
            s->side ^= 1;
        }
    next:
        y = y + 40.0f;
    }
    s->scroll += speed;
    if (s->fade == 0) {
        if (t >= 7640 || (g_main_player->pressed & 0x8000)) {
            s->fade++;
            fade_start(6, 128);
            if (g_main_player->pressed & 0x8000) bgm_fade_out(1024);
        }
    } else {
        if (s->fade++ > 128) return 1;
        else if (s->fade == 64) {
            bgm_stop();
            file_queue_abort();
            if (g_system_mode != 63) stage_load_start(stage_get_character_home(g_main_player->disc));
            else mission_request_data_load();
        }
    }
    return t > 7768;
}
/* Runs the current part and goes on to the next when it ends. */
int ending_update(void)
{
    Show *s = &g_mode_work;
    if (g_ending_phase_table[s->phase]()) {
        if (!(g_system_mode == 37 || g_system_mode == 63)) return 1;
        if ((unsigned)++s->phase < 2u) ;
        else return 1;
        s->tick = 0;
    }
    return 0;
}
