/* @unit 8c0c9a00-8c0cb8a0 @fill NOP:00 -round=zero -speed */
/* The ranking screens: survival, extra survival, arcade and time attack. */
#include "game/save.h"

typedef struct {
    int state;
    int active;
    float x, y, ex, ey; /**/
    char pad_18[48 - 24];
    int count;
} Row;

typedef struct {
    int value;
    short minute, second, centi;
} Time;

typedef struct {
    float x, y, z;
    float w, h;
} Bar;

typedef struct {
    int face[2];
    Bar bar;
    unsigned int color[4];
} BarWork;

extern BarWork g_ranking_face_work[];
extern void render_gradient_box(Bar *r, unsigned int *color, int n, int m);

typedef struct { int unk_00[2]; unsigned int address; } Writer;
typedef struct {
    float x, y, w, h;
    float u, v, uw, vh;
    float z;
    unsigned int *color;
    unsigned int tsp, texture;
} ColorQuad;
typedef struct {
    unsigned int command;
    float x, y, z, u, v;
    unsigned int color;
    int offset_color;
} Vertex;

typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char pad_0C[0x1C - 0x0C];
    unsigned int address;
    char pad_20[0x40 - 0x20];
} Texture;

extern Writer *g_vertex_buffer_desc;
extern Texture g_texture_table[];
void render_draw_gouraud_sprite(ColorQuad *q);

extern int g_ranking_titles_loaded;
extern int g_ranking_state;
extern char *g_ranking_title_id;
extern Row g_ranking_time_rows[19];
extern SaveState g_save_records;
extern char *g_ranking_ordinals[];
extern int g_ranking_top_row_y[3];
extern char g_text_alpha_mode;
extern char g_ranking_time_attack_title[], g_ranking_time_row_fmt[], g_ranking_time_row_shadow_fmt[], g_ranking_time_row_front_fmt[];
extern void kmSetUserClipping(Writer **p, int a, int x0, int y0, int x1, int y1);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void text_printf(char *fmt, ...);
extern int character_count_unlocked(void);
extern void text_set_alpha(unsigned int color, int a);
extern void math_split_time(Time *time, unsigned int value);
void ranking_draw_row_line(float x, float y, float z, int n, int level);
void ranking_draw_face(float x, float y, int tex, int alpha, float z);

typedef struct {
    int state;
    int active;
    float x, y, ex, ey;
    char pad_18[40 - 24];
    int count;
} WinRow;

typedef struct {
    int buffer;
    int loaded;
    int unk_08;
    int textures_ready;
    int textures[3];
} TitleLoader;

typedef struct {
    int frame;
    int board;
} RankingState;

extern TitleLoader g_ranking_title_loader;
extern WinRow g_ranking_survival_rows[19];
extern int g_ranking_title_textures[];
extern int g_system_mode_time;
extern int g_stage_base_index;
extern short *g_stage_center_point;
extern char g_ranking_texture_width_error_msg[], g_ranking_texture_height_error_msg[];
extern char g_ranking_survival_title[], g_ranking_win_text[], g_ranking_wins_text[], g_ranking_streak_row_fmt[], g_ranking_streak_row_shadow_fmt[], g_ranking_streak_row_front_fmt[];
extern char g_ranking_extra_survival_title[], g_ranking_arcade_title[];
extern int archive_get_entry(int file, int n);
extern void texture_clear_transparent_pixels(int p);
extern int scroll_load_texture(int w, int h, int format, unsigned int flags, int p);
extern int kmQueryFinishLastTextureDMA(void);
extern void stage_place_fighters(int n);
extern void stage_update(void);
extern void text_reset(void);
extern void camera_update(void);
void ranking_draw_title_strip(char *p, int y, int n, int m);
int ranking_draw(void);
void ranking_draw_survival(void);
void ranking_draw_extra_survival(void);
void ranking_draw_arcade(void);
void ranking_draw_time_attack(void);

void ranking_upload_title_textures(void)
{
    int i;
    int n;
    int p;
    int q;
    int file = g_ranking_title_loader.buffer;

    for (i = 0; i < 3; i++) {
        p = archive_get_entry(file, i);
        texture_clear_transparent_pixels(p);
        q = p;
        q += 32;
        n = scroll_load_texture(512, 64, 0x900, 0x80000001, q);
        while (kmQueryFinishLastTextureDMA())
            ;
        g_ranking_title_loader.textures[i] = (unsigned short)n;
    }
    g_ranking_title_loader.textures_ready = 1;
}

int ranking_update(void)
{
    int n;
    int limit;
    CameraState *cs;
    TitleLoader *m;
    short *p = g_stage_center_point;

    stage_place_fighters(g_stage_base_index);
    m = &g_ranking_title_loader;
    if (m->loaded == 1 && m->textures_ready == 0)
        ranking_upload_title_textures();
    stage_update();
    text_reset();
    cs = &g_camera_state;
    cs->mode = 16;
    cs->target_x = p[0] / 1000.0f;
    cs->target_y = 1.5f;
    cs->target_z = p[1] / 1000.0f;
    cs->distance = 15.0f;
    cs->pitch = -0.015625f;
    cs->yaw += 0.000244140625f;
    cs->ease_rate = 1.0f;
    camera_update();
    n = character_count_unlocked();
    ranking_draw();
    n -= 10; limit = 1500; limit += n * 75;
    if (g_system_mode_time == limit - 40)
        fade_start(6, 40);
    return g_system_mode_time > limit;
}

void ranking_draw_textured_row(float x, float y, float z, float w, float h, int id, int row, int alpha, int tw, int th)
{
    int us;
    unsigned int *address;
    unsigned int *head;
    Texture *tex;
    Vertex *v;
    int vs;
    unsigned char rgba[4];
    Vertex *n;
    register unsigned int page;
    tex = &g_texture_table[id];
    switch (tw) {
    case 32:
        us = 16;
        if (0) us = 1; /* SHC regalloc barrier */
        break;
    case 64:
        goto u64;
    case 128:
        if (0) debug_log_stub(0, 1, 2); /* SHC regalloc barrier */
        us = 32;
        break;
    case 256:
        us = 40;
        break;
    case 512:
        us = 48;
        break;
    default:
        debug_print_stub(g_ranking_texture_width_error_msg);
    u64:
        us = 24;
        break;
    }
    switch (th) {
    case 32:
        vs = 2;
        break;
    case 64:
        goto v64;
    case 128:
        vs = 4;
        break;
    case 256:
        if (0) us = 1; /* SHC regalloc barrier */
        vs = 5;
        break;
    case 512:
        if (0) vs = 0; /* SHC regalloc barrier */
        vs = 6;
        break;
    default:
        debug_print_stub(g_ranking_texture_height_error_msg);
    v64:
        vs = 3;
        break;
    }
    address = &g_vertex_buffer_desc->address;
    *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C = *address >> 24;
    head = (unsigned int *)((*address & 0x3FFFFFF) | 0xE0000000);
    head[0] = 0x8280000A;
    head[1] = 0x88000000;
    head[2] = us | vs | 0x94B000C0;
    head[3] = ((tex->address >> 3) & 0x1FFFFF) | tex->format;
    prefetch(head);
    n = (Vertex *)head + 1; v = n;
    v[1].command = 0xE0000000; v->command = 0xE0000000;
    v->x = x; v->y = y; v->z = z;
    v->u = 0.0f;
    v->v = row * 0.5f + 0.0f;
    v->color = (((unsigned char)alpha << 24) | 0xFFFFFF);
    prefetch(v); v++;
    v->x = w + x; v->y = y; v->z = z;
    v->u = row * 7.0f + 1.0f;
    v->v = row * 0.5f + 0.0f;
    v->color = (((unsigned char)alpha << 24) | 0xFFFFFF);
    prefetch(v); v++;
    v->x = x;
    v->y = y + h;
    v->z = z;
    v->u = 0.0f;
    v->v = row * 0.5f + 0.5f;
    v->color = (((unsigned char)alpha << 24) | 0xFFFFFF);
    prefetch(v++);
    v->x = x + w;
    v->y = y + h;
    v->z = z;
    v->u = row * 7.0f + 1.0f;
    v->v = row * 0.5f + 0.5f;
    v->color = (((unsigned char)alpha << 24) | 0xFFFFFF);
    v->command = 0xF0000000;
    prefetch(v); v++;
    page = 0xFC000000;
    page &= *address;
    page |= (unsigned int)v & 0x3FFFFFF;
    *address = page;
}

void ranking_draw_title_strip(char *p, int y, int n, int m)
{
    Sprite q;
    int tex;
    Sprite *s = &q;

    switch (m) {
    case 1:
        n = n + 10.0f;
        break;
    }
    switch (m) {
    case 2:
        n = n + 10.0f;
        break;
    }
    tex = g_ranking_title_textures[m];
    s->x = y;
    s->y = n;
    s->z = 1.99f;
    s->w = 640.0f;
    s->h = 64.0f;
    s->tex = tex;
    s->rotation = 0;
    s->alpha = -2;
    s->u = 512;
    s->v = 64;
    s->brightness = 1.0f;
    render_draw_sprite(s);
}

int ranking_draw(void)
{
    RankingState *m;

    kmSetUserClipping(&g_vertex_buffer_desc, 2, 0, 0, 20, 13);
    m = (RankingState *)&g_ranking_state;
    switch (m->board) {
    case 0:
        ranking_draw_survival();
        break;
    case 1:
        ranking_draw_extra_survival();
        break;
    case 2:
        ranking_draw_arcade();
        break;
    case 3:
        ranking_draw_time_attack();
        break;
    default:
        ranking_draw_arcade();
        break;
    }
    m->frame++;
    return m->board;
}

void ranking_draw_survival(void)
{
    int y0;
    register int k;
    register int i;
    register float x;
    register int id;
    int level;
    char buf[8];
    char *p;
    BarWork *b;
    int c;
    register float ey;
    register int n;
    char **names;
    register float y;
    register float ex;

    n = character_count_unlocked();
    if (g_ranking_titles_loaded == 1) {
        char *f = g_ranking_title_id;
        y0 = g_ranking_state * 8 - 720 > 0 ? 0 : g_ranking_state * 8 - 720;
        ranking_draw_title_strip(f, y0, 24, 0);
    }
    text_printf_centered(320.0f, 36.0f, g_ranking_survival_title, 1, 0);
    i = n;
    i--;
    while (i >= 0) {
        x = g_ranking_survival_rows[i].x;
        y = g_ranking_survival_rows[i].y;
        ex = g_ranking_survival_rows[i].ex;
        ey = g_ranking_survival_rows[i].ey;
        n = g_save_records.survival_ranking[i].score < 999 ? g_save_records.survival_ranking[i].score : 999;
        if (g_ranking_survival_rows[i].active == 1) {
            switch (g_ranking_survival_rows[i].state) {
            case 0:
                x -= 8.0f;
                ex += 8.0f;
                for (p = &buf[0]; p < &buf[5]; p++)
                    *p = 0;
                if (n == 1)
                    strcpy(buf, g_ranking_win_text);
                else
                    strcpy(buf, g_ranking_wins_text);
                text_printf(g_ranking_streak_row_fmt, 128, 1, x - 14.0f, y + 2.0f, g_ranking_ordinals[i], g_save_records.survival_ranking[i].name, n, buf);
                text_printf(g_ranking_streak_row_fmt, 128, 1, ex - 14.0f, ey + 2.0f, g_ranking_ordinals[i], g_save_records.survival_ranking[i].name, n, buf);
                text_printf(g_ranking_streak_row_fmt, 128, 0, x - 16.0f, y, g_ranking_ordinals[i], g_save_records.survival_ranking[i].name, n, buf);
                text_printf(g_ranking_streak_row_fmt, 128, 0, ex - 16.0f, ey, g_ranking_ordinals[i], g_save_records.survival_ranking[i].name, n, buf);
                id = g_save_records.survival_ranking[i].id;
                b = &g_ranking_face_work[id];
                ranking_draw_face(x + 100.0f, y - 50.0f, b->face[0], (char)128, 1.2f);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(ex + 100.0f, ey - 50.0f, b->face[0], (char)128, 1.2f);
                if (x < 81.0f) {
                    x = 81.0f;
                    g_ranking_survival_rows[i].state = 2;
                }
                break;
            case 2:
                c = g_ranking_survival_rows[i].count;
                level = c * 4 + 128;
                if ((unsigned int)level >= 255)
                    level = 255;
                if (!(g_ranking_state & 1))
                    y += 2.0f;
                k = i - 1;
                if (i < 3)
                    if (!(y < g_ranking_top_row_y[i])) {
                    y = g_ranking_top_row_y[i];
                    if (i > 0)
                        g_ranking_survival_rows[k].active = 1;
                }
                if (k < 0)
                    k = 0;
                if (k > 0 && y > 213.0f && g_ranking_survival_rows[k].active != 1)
                    g_ranking_survival_rows[k].active = 1;
                if (y > 550.0f)
                    g_ranking_survival_rows[i].active = 0;
                ranking_draw_row_line(x + 8.0f, y + 12.0f, 480.0f, i, c);
                if (0) level = c; /* SHC regalloc barrier */
                for (p = &buf[0]; p < &buf[5]; p++)
                    *p = 0;
                if (n == 1)
                    strcpy(buf, g_ranking_win_text);
                else
                    strcpy(buf, g_ranking_wins_text);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_streak_row_shadow_fmt, level, x - 14.0f, y + 2.0f, g_ranking_ordinals[i], g_save_records.survival_ranking[i].name, n, buf);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_streak_row_front_fmt, level, x - 16.0f, y, g_ranking_ordinals[i], g_save_records.survival_ranking[i].name, n, buf);
                id = g_save_records.survival_ranking[i].id;
                b = &g_ranking_face_work[id];
                ranking_draw_face(x + 100.0f, y - 50.0f, b->face[0], level, 1.2f);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(x + 164.0f, 450.0f, b->face[0], level, 1.2f);
                g_ranking_survival_rows[i].count++;
                break;
            }
            g_ranking_survival_rows[i].x = x;
            g_ranking_survival_rows[i].y = y;
            g_ranking_survival_rows[i].ex = ex;
            g_ranking_survival_rows[i].ey = ey;
        }
        i--;
    }
}

void ranking_draw_extra_survival(void)
{
    int y0;
    register int k;
    register int i;
    register float x;
    register int id;
    int level;
    char buf[8];
    char *p;
    BarWork *b;
    int c;
    register float ey;
    register int n;
    char **names;
    register float y;
    register float ex;

    n = character_count_unlocked();
    if (g_ranking_titles_loaded == 1) {
        char *f = g_ranking_title_id;
        y0 = g_ranking_state * 8 - 720 > 0 ? 0 : g_ranking_state * 8 - 720;
        ranking_draw_title_strip(f, y0, 24, 0);
    }
    text_printf_centered(320.0f, 36.0f, g_ranking_extra_survival_title, 1, 0);
    i = n;
    i--;
    while (i >= 0) {
        x = g_ranking_survival_rows[i].x;
        y = g_ranking_survival_rows[i].y;
        ex = g_ranking_survival_rows[i].ex;
        ey = g_ranking_survival_rows[i].ey;
        n = g_save_records.extra_survival_ranking[i].score < 999 ? g_save_records.extra_survival_ranking[i].score : 999;
        if (g_ranking_survival_rows[i].active == 1) {
            switch (g_ranking_survival_rows[i].state) {
            case 0:
                x -= 8.0f;
                ex += 8.0f;
                for (p = &buf[0]; p < &buf[5]; p++)
                    *p = 0;
                if (n == 1)
                    strcpy(buf, g_ranking_win_text);
                else
                    strcpy(buf, g_ranking_wins_text);
                text_printf(g_ranking_streak_row_fmt, 128, 1, x - 14.0f, y + 2.0f, g_ranking_ordinals[i], g_save_records.extra_survival_ranking[i].name, n, buf);
                text_printf(g_ranking_streak_row_fmt, 128, 1, ex - 14.0f, ey + 2.0f, g_ranking_ordinals[i], g_save_records.extra_survival_ranking[i].name, n, buf);
                text_printf(g_ranking_streak_row_fmt, 128, 0, x - 16.0f, y, g_ranking_ordinals[i], g_save_records.extra_survival_ranking[i].name, n, buf);
                text_printf(g_ranking_streak_row_fmt, 128, 0, ex - 16.0f, ey, g_ranking_ordinals[i], g_save_records.extra_survival_ranking[i].name, n, buf);
                id = g_save_records.extra_survival_ranking[i].id;
                b = &g_ranking_face_work[id];
                ranking_draw_face(x + 100.0f, y - 50.0f, b->face[0], (char)128, 1.2f);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(ex + 100.0f, ey - 50.0f, b->face[0], (char)128, 1.2f);
                if (x < 81.0f) {
                    x = 81.0f;
                    g_ranking_survival_rows[i].state = 2;
                }
                break;
            case 2:
                c = g_ranking_survival_rows[i].count;
                level = c * 4 + 128;
                if ((unsigned int)level >= 255)
                    level = 255;
                if (!(g_ranking_state & 1))
                    y += 2.0f;
                k = i - 1;
                if (i < 3)
                    if (!(y < g_ranking_top_row_y[i])) {
                    y = g_ranking_top_row_y[i];
                    if (i > 0)
                        g_ranking_survival_rows[k].active = 1;
                }
                if (k < 0)
                    k = 0;
                if (k > 0 && y > 213.0f && g_ranking_survival_rows[k].active != 1)
                    g_ranking_survival_rows[k].active = 1;
                if (y > 550.0f)
                    g_ranking_survival_rows[i].active = 0;
                ranking_draw_row_line(x + 8.0f, y + 12.0f, 480.0f, i, c);
                if (0) level = c; /* SHC regalloc barrier */
                for (p = &buf[0]; p < &buf[5]; p++)
                    *p = 0;
                if (n == 1)
                    strcpy(buf, g_ranking_win_text);
                else
                    strcpy(buf, g_ranking_wins_text);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_streak_row_shadow_fmt, level, x - 14.0f, y + 2.0f, g_ranking_ordinals[i], g_save_records.extra_survival_ranking[i].name, n, buf);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_streak_row_front_fmt, level, x - 16.0f, y, g_ranking_ordinals[i], g_save_records.extra_survival_ranking[i].name, n, buf);
                id = g_save_records.extra_survival_ranking[i].id;
                b = &g_ranking_face_work[id];
                ranking_draw_face(x + 100.0f, y - 50.0f, b->face[0], level, 1.2f);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(x + 164.0f, 450.0f, b->face[0], level, 1.2f);
                g_ranking_survival_rows[i].count++;
                break;
            }
            g_ranking_survival_rows[i].x = x;
            g_ranking_survival_rows[i].y = y;
            g_ranking_survival_rows[i].ex = ex;
            g_ranking_survival_rows[i].ey = ey;
        }
        i--;
    }
}

void ranking_draw_arcade(void)
{
    int y0;
    register int k;
    register int i;
    register float x;
    register int id;
    int level;
    char *label;
    Time time;
    BarWork *b;
    int c;
    register float ey;
    register int n;
    unsigned int score;
    char **names;
    register float y;
    register float ex;

    kmSetUserClipping(&g_vertex_buffer_desc, 2, 0, 0, 20, 13);
    if (g_ranking_titles_loaded == 1) {
        char *f = g_ranking_title_id;
        y0 = g_ranking_state * 8 - 720 > 0 ? 0 : g_ranking_state * 8 - 720;
        ranking_draw_title_strip(f, y0, 24, 1);
    }
    text_printf_centered(320.0f, 36.0f, g_ranking_arcade_title, 1, 0);
    n = character_count_unlocked();
    text_set_alpha(0x94000000, 255);
    i = n;
    i--;
    while (i >= 0) {
        x = g_ranking_time_rows[i].x;
        y = g_ranking_time_rows[i].y;
        ex = g_ranking_time_rows[i].ex;
        ey = g_ranking_time_rows[i].ey;
        if (g_ranking_time_rows[i].active == 1) {
            switch (g_ranking_time_rows[i].state) {
            case 0:
                x -= 8.0f;
                ex += 8.0f;
                score = g_save_records.arcade_ranking[i].score;
                label = g_ranking_ordinals[i];
                math_split_time(&time, score);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 1, 128, x - 14.0f, y + 2.0f, label, g_save_records.arcade_ranking[i].name, time.minute, time.second, time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 1, 128, ex - 14.0f, ey + 2.0f, label, g_save_records.arcade_ranking[i].name, time.minute, time.second, time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 0, 128, x - 16.0f, y, label, g_save_records.arcade_ranking[i].name, time.minute, time.second, time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 0, 128, ex - 16.0f, ey, label, g_save_records.arcade_ranking[i].name, time.minute, time.second, time.centi);
                id = g_save_records.arcade_ranking[i].id;
                b = &g_ranking_face_work[id];
                ranking_draw_face(x + 100.0f, y - 50.0f, b->face[0], (char)128, 1.2f);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(ex + 100.0f, ey - 50.0f, b->face[0], (char)128, 1.2f);
                if (x < 81.0f) {
                    x = 81.0f;
                    g_ranking_time_rows[i].state = 2;
                }
                break;
            case 2:
                c = g_ranking_time_rows[i].count;
                level = c * 4 + 128;
                if ((unsigned int)level >= 255)
                    level = 255;
                if (!(g_ranking_state & 1))
                    y += 2.0f;
                k = i - 1;
                if (i < 3)
                    if (!(y < g_ranking_top_row_y[i])) {
                    y = g_ranking_top_row_y[i];
                    if (i > 0)
                        g_ranking_time_rows[k].active = 1;
                }
                if (k < 0)
                    k = 0;
                if (k > 0 && y > 213.0f && g_ranking_time_rows[k].active != 1)
                    g_ranking_time_rows[k].active = 1;
                if (y > 550.0f)
                    g_ranking_time_rows[i].active = 0;
                ranking_draw_row_line(x + 8.0f, y + 12.0f, 480.0f, i, c);
                score = g_save_records.arcade_ranking[i].score;
                names = &g_ranking_ordinals[i];
                math_split_time(&time, score);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_shadow_fmt, level, x - 14.0f, y + 2.0f, *names, g_save_records.arcade_ranking[i].name, time.minute, time.second, time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_front_fmt, level, x - 16.0f, y, *names, g_save_records.arcade_ranking[i].name, time.minute, time.second, time.centi);
                id = g_save_records.arcade_ranking[i].id;
                b = &g_ranking_face_work[id];
                ranking_draw_face(x + 100.0f, y - 50.0f, b->face[0], level, 1.2f);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(x + 164.0f, 450.0f, b->face[0], level, 1.2f);
                g_ranking_time_rows[i].count++;
                break;
            }
            g_ranking_time_rows[i].x = x;
            g_ranking_time_rows[i].y = y;
            g_ranking_time_rows[i].ex = ex;
            g_ranking_time_rows[i].ey = ey;
        }
        i--;
    }
}

void ranking_arcade_noop_stub(void)
{
}

void ranking_draw_time_attack(void)
{
    int y0;
    register int k;
    register int i;
    register float x;
    register int id;
    int level;
    char *label;
    Time time;
    BarWork *b;
    int c;
    register float ey;
    register int n;
    unsigned int score;
    char **names;
    register float y;
    register float ex;

    kmSetUserClipping(&g_vertex_buffer_desc, 2, 0, 0, 20, 13);
    if (g_ranking_titles_loaded == 1) {
        char *f = g_ranking_title_id;
        y0 = g_ranking_state * 8 - 720 > 0 ? 0 : g_ranking_state * 8 - 720;
        ranking_draw_title_strip(f, y0, 24, 2);
    }
    text_printf_centered(320.0f, 36.0f, g_ranking_time_attack_title, 1, 0);
    n = character_count_unlocked();
    text_set_alpha(0x94000000, 255);
    i = n;
    i--;
    while (i >= 0) {
        x = g_ranking_time_rows[i].x;
        y = g_ranking_time_rows[i].y;
        ex = g_ranking_time_rows[i].ex;
        ey = g_ranking_time_rows[i].ey;
        if (g_ranking_time_rows[i].active == 1) {
            switch (g_ranking_time_rows[i].state) {
            case 0:
                x -= 8.0f;
                ex += 8.0f;
                score = g_save_records.time_attack_ranking[i].score;
                label = g_ranking_ordinals[i];
                math_split_time(&time, score);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 1, 128, x - 14.0f, y + 2.0f, label, g_save_records.time_attack_ranking[i].name, time.minute, time.second, time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 1, 128, ex - 14.0f, ey + 2.0f, label, g_save_records.time_attack_ranking[i].name, time.minute, time.second, time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 0, 128, x - 16.0f, y, label, g_save_records.time_attack_ranking[i].name, time.minute, time.second, time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_fmt, 0, 128, ex - 16.0f, ey, label, g_save_records.time_attack_ranking[i].name, time.minute, time.second, time.centi);
                id = g_save_records.time_attack_ranking[i].id;
                b = &g_ranking_face_work[id];
                ranking_draw_face(x + 100.0f, y - 50.0f, b->face[0], (char)128, 1.2f);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(ex + 100.0f, ey - 50.0f, b->face[0], (char)128, 1.2f);
                if (x < 81.0f) {
                    x = 81.0f;
                    g_ranking_time_rows[i].state = 2;
                }
                break;
            case 2:
                c = g_ranking_time_rows[i].count;
                level = c * 4 + 128;
                if ((unsigned int)level >= 255)
                    level = 255;
                if (!(g_ranking_state & 1))
                    y += 2.0f;
                k = i - 1;
                if (i < 3)
                    if (!(y < g_ranking_top_row_y[i])) {
                    y = g_ranking_top_row_y[i];
                    if (i > 0)
                        g_ranking_time_rows[k].active = 1;
                }
                if (k < 0)
                    k = 0;
                if (k > 0 && y > 213.0f && g_ranking_time_rows[k].active != 1)
                    g_ranking_time_rows[k].active = 1;
                if (y > 550.0f)
                    g_ranking_time_rows[i].active = 0;
                ranking_draw_row_line(x + 8.0f, y + 12.0f, 480.0f, i, c);
                if (0) /* SHC regalloc barrier */
                    return;
                names = &g_ranking_ordinals[i];
                math_split_time(&time, g_save_records.time_attack_ranking[i].score);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_shadow_fmt, level, x - 14.0f, y + 2.0f, *names, g_save_records.time_attack_ranking[i].name, time.minute, time.second, time.centi);
                g_text_alpha_mode = 4;
                text_printf(g_ranking_time_row_front_fmt, level, x - 16.0f, y, *names, g_save_records.time_attack_ranking[i].name, time.minute, time.second, time.centi);
                id = g_save_records.time_attack_ranking[i].id;
                b = &g_ranking_face_work[id];
                ranking_draw_face(x + 100.0f, y - 50.0f, b->face[0], level, 1.2f);
                if (0) /* SHC regalloc barrier */
                    debug_log_stub(0, id);
                ranking_draw_face(x + 164.0f, 450.0f, b->face[0], level, 1.2f);
                g_ranking_time_rows[i].count++;
                break;
            }
            g_ranking_time_rows[i].x = x;
            g_ranking_time_rows[i].y = y;
            g_ranking_time_rows[i].ex = ex;
            g_ranking_time_rows[i].ey = ey;
        }
        i--;
    }
}

void ranking_time_attack_noop_stub(void)
{

}

void ranking_row_noop_stub(void)
{

}

void ranking_draw_row_line(float x, float y, float z, int n, int level)
{
    Bar *r;
    unsigned int a;
    unsigned int c;
    BarWork *w;

    r = &g_ranking_face_work[n].bar;
    r->x = x;
    r->y = y;
    r->z = z;
    r->w = 24.0f;
    r->h = 1.5f;
    a = level * 3;
    if (a > 128)
        a = 128;
    w = &g_ranking_face_work[n];
    c = a << 24;
    w->color[0] = c | 0x108080;
    w->color[1] = c | 0x1010A0;
    w->color[2] = c | 0x101080;
    c |= 0x10A010;
    w->color[3] = c;
    if (0) /* SHC regalloc barrier */
        debug_print_stub(0, c);
    render_gradient_box(r, w->color, 2, 0);
}

void ranking_draw_face(float x, float y, int tex, int alpha, float z)
{
    int white;
    ColorQuad q;
    register unsigned int *p;
    unsigned int color[4];
    register Texture *t;
    float vh;

    union { unsigned char b[4];
    unsigned int w;
}
c;
float w;
float u;
register float uw;
float h;
w = 62.0f;
h = 88.0f;
z += 0.5f;
t = &g_texture_table[tex];
white = 255;
c.b[3] = alpha;
if (0) /* SHC regalloc barrier */
    white = 0;
c.b[2] = white;
c.b[1] = white;
c.b[0] = white;
for (p = color; p < 4 + color; ) {
    *p++ = c.w;
    *p = c.w;
    p++;
    c.w;
}
q.x = x;
q.y = y;
q.z = z;
q.w = w;
u = 0.0f;
q.h = h;
uw = 0.96875f;
vh = 0.6875f;
q.u = u;
q.v = u;
q.uw = uw;
q.vh = vh;
q.color = color;
q.tsp = 0x94B000DC;
if (0) /* SHC regalloc barrier */
    debug_print_stub(0, 1);
q.texture = t->address >> 3 & 0x1FFFFF | t->format;
render_draw_gouraud_sprite(&q);
}

void render_draw_gouraud_sprite(ColorQuad *q)
{
    register unsigned int *address = &g_vertex_buffer_desc->address;
    register unsigned int base;
    register unsigned int out;
    register unsigned int page;
    register Vertex *n;
    Vertex *v;

    *(unsigned int *)0xFF000038 = *(unsigned int *)0xFF00003C = *address >> 24;
    base = 0xE0000000;
    out = *address & 0x3FFFFFF;
    out |= base;
    ((unsigned int *)out)[0] = 0x8282000A;
    ((unsigned int *)out)[1] = 0x88000000;
    ((unsigned int *)out)[2] = q->tsp;
    ((unsigned int *)out)[3] = q->texture;
    prefetch((void *)out);
    n = (Vertex *)out + 1;
    v = n;
    n = v + 1;
    v->command = n->command = base;
    v->offset_color = n->offset_color = 0;
    v->z = n->z = q->z;
    v->x = q->x;
    v->y = q->y;
    v->u = q->u;
    v->v = q->v;
    v->color = q->color[0];
    prefetch(v);
    v++;
    v->x = q->x + q->w;
    v->y = q->y;
    v->u = q->u + q->uw;
    v->v = q->v;
    v->color = q->color[1];
    prefetch(v);
    v++;
    v->x = q->x;
    v->y = q->y + q->h;
    v->u = q->u;
    v->v = q->v + q->vh;
    v->color = q->color[2];
    prefetch(v);
    v++;
    v->command = 0xF0000000;
    v->x = q->x + q->w;
    v->y = q->y + q->h;
    v->u = q->u + q->uw;
    v->v = q->v + q->vh;
    v->color = q->color[3];
    prefetch(v);
    v++;
    page = 0xFC000000;
    page &= *address;
    page |= (unsigned int)v & 0x3FFFFFF;
    *address = page;
}
