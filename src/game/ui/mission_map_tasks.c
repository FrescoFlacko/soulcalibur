/* @unit 8c058900-8c059720 @fill NOP -round=zero -speed */

typedef struct { short held; } Pad;
typedef struct { int v, sel; } Status;
typedef struct {
    int unk_00;
    int menu[3];
    float x, y, w, h;
    int opened, draw, centered;
    unsigned color;
    int unk_30, flags, hidden;
    Status st;
    int id;
    char unk_48[8];
    short sel;
} Window;
typedef struct { char unk_00[32]; float x, y; char unk_28[16]; int counter, payload; } Task;
typedef struct { int unk_00; float scale; } MenuSlot;
typedef struct { int error; int w, h; char unk_0C[8]; int cols, rows; int col, row, step, done, total; char *pixels; char **slot; } Image;
typedef struct { short id, slot; char unk_04[7]; char hidden; } Place;
typedef struct { char unk_00[4]; short count; char unk_06[42]; Place *places[1]; } Map;
typedef struct {
    int mode;
    char unk_04[28];
    char *buf;
    char unk_24[4];
    Map *map;
    char unk_2C[8];
    int page;
    char unk_38[8];
    int hovered_arrow;
    char unk_44[8];
    float x, y;
} State;
typedef struct { char unk_00[96]; unsigned char pad_kind[140]; int lang; char unk_F0[36]; int tick; } Sys;
typedef struct { char unk_00[36]; int ids[3]; } Files;
typedef struct { char unk_00[12]; int restart; char unk_10[17980]; int slots[1]; } Cache;
typedef struct { int id; char unk_04[20]; float x; char unk_1C[4]; float w; } Panel;
typedef struct { float x0, y0, x1, y1, z; } Quad;

extern Task *g_task_current;
extern State g_mode_work;
extern Sys g_system;
typedef struct { char a[68]; Panel p; } Dlg;
extern char *g_work_ram;
extern Files *g_mission_book;
extern Pad *g_match_pads[];
extern int g_stage_preview_data[];
extern int g_mission_save[];
extern int g_main_player_side;
extern char k_fmt_map_page_button_r[], k_fmt_map_page_button_z[], k_fmt_map_page_button_l[], k_fmt_map_page_button_c[], k_fmt_mission_window_label[];
extern char k_fmt_mission_difficulty_stars[], k_fmt_mission_win_ratio[];
extern char *g_mission_next_map_texts[], *g_mission_difficulty_texts[], *g_mission_win_ratio_texts[], *g_mission_select_destination_texts[];
extern void task_destroy(Task *, int);
extern void menu_window_close(int);
extern MenuSlot *menu_window_get(int);
extern int menu_window_open(int *menu, int, int, Pad *);
extern Status menu_window_update(int id, float z);
extern int mission_is_place_open(int *, int);
extern int input_get_player_port(int);
extern void mission_draw_icon(float x, float y, float z, float w, float ht, int no, int pal, int flip, unsigned color, int mode);
extern void mission_draw_stage_picture(float x, float y, float z, float scale);
extern void menu_draw_bevel_box(float x, float y, float w, float h, float z, unsigned color);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern float text_measure(char *fmt, ...);
extern void text_printf(char *fmt, ...);
extern void text_set_font(int), text_set_color(unsigned), text_set_depth(float), text_set_proportional(int);
extern void jpeg_open(int, int, Image *);
extern void jpeg_decode_next_macroblock(char *);
extern void render_fill_box(Quad *, unsigned, int);

typedef struct { char unk_00[68]; } MapWindowSlot;
typedef struct { char unk_00[0x52a010]; MapWindowSlot slot[4]; } World;
void mission_map_page_arrow_task(void)
{
    Task *t = g_task_current;
    Window *w = (Window *)(t + 1);
    State *g = &g_mode_work;
    Sys *s;
    int found, sel, i, held, mode;
    Map *map;
    Place *p;
    float x, d, inside, mx, my, cy, half, z;
    unsigned color;

    mode = g->mode;
    if (g->mode == 4 || mode == 3) {
        if (w->id < 0) {
            task_destroy(t, 0);
            return;
        }
    close:
        switch (w->st.v) {
        case 2:
        case 1:
            menu_window_close(w->id);
        }
        w->st = menu_window_update(w->id, 400.0f);
        if (w->st.v == 0) w->id = -1;
        return;
    }
    if (mode == 5) return;
    found = 0;
    sel = w->sel + g->page;
    map = g->map;
    if (sel < 0 || sel >= 3) goto close;
    for (i = 0; i < map->count; i++) {
        p = map->places[i];
        if (p->slot != sel) continue;
        if (p->hidden || !mission_is_place_open(g_mission_save, p->id)) continue;
        else {
            found = 1;
            break;
        }
    }
    if (!found) goto close;
    cy = 240.0f;
    x = (float)(w->sel < 0 ? 8 : 568);
    color = 0xffe8e8e8;
    s = &g_system;
    half = 32.0f;
    z = 200.0f;
    d = (float)(s->tick >> 2 & 7);
    if (w->sel > 0) mission_draw_icon(x + d + half, cy, z, 64.0f, half, 160, 32, 1, color, 0);
    else mission_draw_icon(x - d + half, cy, z, 64.0f, half, 160, 32, 0, color, 0);
    if (g->mode == 2) {
        held = s->pad_kind[input_get_player_port(g_main_player_side)] & 128;
        if (w->sel > 0) {
            if (!held) text_printf_centered(x + half, 264.0f, k_fmt_map_page_button_r, z);
            else text_printf_centered(x + half, 264.0f, k_fmt_map_page_button_z, z);
        } else {
            if (!held) text_printf_centered(x + half, 264.0f, k_fmt_map_page_button_l, z);
            else text_printf_centered(x + half, 264.0f, k_fmt_map_page_button_c, z);
        }
    }
    mx = g->x - x;
    my = g->y - cy;
    inside = (float)(my > -16.0f && my < 16.0f && mx >= 0.0f && mx < 64.0f);
    if (w->id < 0) {
        if (inside) {
            w->menu[0] = 0;
            w->menu[1] = 0;
            w->menu[2] = 0;
            w->w = 220.0f;
            w->h = 34.0f;
            w->x = x - w->w / 2.0f + -8.0f;
            w->y = 292.0f;
            w->opened = 0;
            w->draw = 0;
            w->color = 0xff000080;
            w->hidden = 0;
            w->flags = 0;
            if (w->x < 8.0f) w->x = 8.0f;
            else if (w->x + w->w > 632.0f) w->x = 632.0f - w->w;
            w->id = menu_window_open(w->menu, 0, -2, 0);
            g->hovered_arrow = w->sel;
        }
    } else {
        switch (w->st.v) {
        case 2:
        case 1:
            if (inside == 0.0f) menu_window_close(w->id);
            else g->hovered_arrow = w->sel;
        }
    }
    if (w->id >= 0) {
        w->st = menu_window_update(w->id, 400.0f);
        if (w->st.v == 0) w->id = -1;
        if (w->id >= 0 && w->st.v == 2)
            text_printf(k_fmt_mission_window_label, w->x + 18.0f, w->y + 8.0f, 500.0f, color, g_mission_next_map_texts[s->lang - 1]);
    }
}

void mission_stage_picture_task(void)
{
    Task *t = g_task_current;
    Panel *p = (Panel *)&((World *)g_work_ram)->slot[1];
    if (g_mode_work.mode != 5) if (p->id < 0) {
        task_destroy(t, 0);
        return;
    }
    if (p->id >= 0) {
        MenuSlot *m = menu_window_get(p->id); mission_draw_stage_picture(p->x + p->w / 2.0f, 88.0f, 400.0f, m->scale);
    }
}

void mission_points_display_task(void)
{
    Task *t = g_task_current;
    Panel *p = (Panel *)&((World *)g_work_ram)->slot[1];
    MenuSlot *m;
    float x, y, w, h, cx, cy, sy;

    if (g_mode_work.mode != 5) if (p->id < 0) {
        task_destroy(t, 0);
        return;
    }
    if (p->id < 0) return;
    m = menu_window_get(p->id);
    if ((unsigned short)t->payload == 0) {
        h = 61.0f;
        w = 136.0f;
    } else {
        h = 98.0f;
        w = 156.0f;
    }
    x = p->x + (p->w + 256.0f) / 2.0f + 8.0f;
    y = -(h / 2.0f) + 88.0f;
    cx = x + w / 2.0f;
    cy = h / 2.0f + y;
    w *= m->scale;
    h *= m->scale;
    x = cx - w / 2.0f;
    y = cy - h / 2.0f;
    menu_draw_bevel_box(x, y, w, h, 800.0f, 0xd0003020);
    if (m->scale < 1.0f) return;
    text_set_depth(900.0f);
    text_set_color(0xffe8e8e8);
    text_set_font(4);
    text_printf_centered(x + w / 2.0f, y + 8.0f, g_mission_difficulty_texts[g_system.lang - 1]);
    y += 21.0f;
    {
    char buf[8];
    int i;
    for (i = 0; i < (unsigned)t->counter; i++) buf[i] = '*';
    buf[i] = 0;
    text_printf_centered((float)(int)(x + w / 2.0f), y + 12.0f, k_fmt_mission_difficulty_stars, 0xffe8e800, buf);
    }
    text_set_color(0xffe8e8e8);
    y += 30.0f;
    if ((unsigned short)t->payload) {
        text_set_font(4);
        text_printf_centered(x + w / 2.0f, y, g_mission_win_ratio_texts[g_system.lang - 1]);
        y += 15.0f;
        {
        unsigned n;
        text_printf_centered((float)(int)x + w / 2.0f, y + 8.0f, k_fmt_mission_win_ratio, 900.0f, 0xffe8e800, (unsigned short)(n >> 16), (unsigned short)(n = t->payload));
        }
    }
}

typedef struct { char unk_00[0x2c8000]; char buf[0x300000]; } Heap;
void mission_picture_decode_task(void)
{
    Task *t = g_task_current; int n = g_task_current->counter; Files *f = g_mission_book; Image *im = (Image *)(t + 1); int *tab; int m;

    if (g_mode_work.mode == 4 || g_mode_work.mode == 3) {
        task_destroy(t, 0);
        return;
    }
    tab = g_stage_preview_data;
    if (((Cache *)(((Heap *)g_work_ram)->buf + 0x262000))->restart != 0 && t->payload != 0) {
        if (n < 3) n = f->ids[n];
        else n = tab[n - 3];
        jpeg_open(n, 0x80000, im);
        goto init;
    }
    if (t->payload == 0) {
        int id; char **slot;
        do {
            Files *v;
            m = t->counter = t->counter + 1;
            v = f;
            if (m >= 30) {
                task_destroy(t, 0);
                return;
            }
            if (m < 3) {
                slot = &((char **)(((Heap *)g_work_ram)->buf + 0x262000))[m];
                id = v->ids[m];
            } else {
                slot = (char **)((Cache *)(((Heap *)g_work_ram)->buf + 0x262000))->slots + (m - 3);
                id = tab[m - 3];
            }
        } while (*slot != 0);
        jpeg_open(id, 0x80000, im);
        if (im->error != 0) {
            *slot = (char *)id;
            goto end;
        }
        im->pixels = g_mode_work.buf;
        g_mode_work.buf = ((im->w * im->h * 2 + 31) & -32) + g_mode_work.buf;
        im->slot = slot;
init:
        im->done = im->row = im->col = 0;
        im->step = im->w / 2;
        im->total = im->cols * im->rows;
        t->payload = 1;
end:
        ((Cache *)(((Heap *)g_work_ram)->buf + 0x262000))->restart = 0;
        return;
    }
    {
        int i, row, col, done;
        col = im->col;
        row = im->row;
        done = im->done;
        for (i = 0; i < 20; i++) {
            char *q = im->pixels;
            q += (col * 8 + row * 16) * 4;
            jpeg_decode_next_macroblock(q);
            col++;
            if (col >= im->cols) {
                row += im->step;
                col = 0;
            }
            if (++done >= im->total) {
                t->payload = 0;
                *im->slot = im->pixels;
                break;
            }
        }
        im->col = col;
        im->row = row;
        im->done = done;
    }
}

void mission_destination_window_task(void)
{
    Task *t = g_task_current;
    Window *w = (Window *)(t + 1);
    switch (g_mode_work.mode) {
    case 2:
    case 6:
        if (w->id < 0) {
            w->menu[0] = 0;
            w->menu[1] = 0;
            w->menu[2] = 0;
            text_set_font(4);
            text_set_proportional(0);
            w->w = text_measure(g_mission_select_destination_texts[g_system.lang - 1]) + 16.0f;
            w->h = 34.0f;
            w->x = (float)((640 - (int)w->w) / 2);
            w->y = 40.0f;
            w->opened = 0;
            w->draw = 0;
            w->centered = 1;
            w->color = 0xc0000080;
            w->flags = 1;
            w->hidden = 0;
            w->id = menu_window_open(w->menu, 0, -2, g_match_pads[0]);
        } else if (w->st.v == 2) {
            text_set_font(4);
            text_set_color(0xffe8e8e8);
            text_set_depth(700.0f);
            text_printf_centered(w->x + w->w / 2.0f, w->y + 8.0f, g_mission_select_destination_texts[g_system.lang - 1]);
        }
        break;
    default:
        if (w->id >= 0 && (w->st.v == 2 || w->st.v == 1)) menu_window_close(w->id);
    }
    if (w->id >= 0) {
        w->st = menu_window_update(w->id, 600.0f);
        if (w->st.v == 0) w->id = -1;
    }
}

void mission_cursor_shadow_task(void)
{
    register Task *t; register unsigned a; int n; int c;
    { Task *u = g_task_current; t = u; n = u->counter++; }
    if (n > 16) {
        task_destroy(t, 0);
        return;
    }
    a = (16 - n) * 256 / 16; if ((unsigned)a >= 256) a = 255;
    a = 0xff000000 | a << 16 | a << 8; mission_draw_icon(t->x, t->y, 299.0f - (float)n, 32.0f, 32.0f, 162, 34, 0, a, 1);
}

void mission_save_darken_task(void)
{
    unsigned color; int n; Quad q; Task *t;
    t = g_task_current;
    if (g_mode_work.mode == 9) {
        n = t->payload++;
        if (n > 16) {
            n = 16; t->payload = 16;
        }
    } else {
        n = t->payload--;
        if (n <= 0) {
            task_destroy(t, 0);
            return;
        }
    }
    q.x0 = 0.0f; q.y0 = 0.0f; q.x1 = 640.0f; q.y1 = 480.0f; q.z = 1000.0f; color = n * 176 / 16 << 24;
    render_fill_box(&q, color, 2);
}

typedef struct { int idle, level; } Dim;

void mission_screen_saver_task(void)
{
    Dim *d; Quad q; int n; unsigned color;
    d = (Dim *)(g_task_current + 1);
    if (g_match_pads[0]->held != 0) {
        d->idle = 0;
        if (d->level > 0) d->level = -d->level;
        else if (d->level < 0) d->level++;
    } else if (d->idle++ >= 18000) {
        if (++d->level > 64) d->level = 64;
        d->idle--;
    } else if (d->level < 0) d->level++;
    if (d->level != 0) {
        n = d->level > 0 ? d->level : -d->level;
        q.x0 = 0.0f; q.y0 = 0.0f; q.x1 = 640.0f; q.y1 = 480.0f; q.z = 3433.0f; color = n * 160 / 64 << 24; render_fill_box(&q, color, 2);
    }
}
