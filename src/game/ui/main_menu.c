/* @unit 8c0f2f80-8c0f41e0 -round=zero -speed */
#include "game/raw_access.h"

typedef struct {
    unsigned short visible;
    unsigned short mark;
} MenuItem;

extern MenuItem g_main_menu_items[];
extern MenuItem g_main_menu_item_extra[];
extern int g_menu_unlock_modes[];
extern int g_menu_unlock_items[];
extern int save_count_cleared_characters(void);
extern int save_is_extra_mode_unlocked(int id);
extern int save_is_mode_seen(int id);

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef struct {
    unsigned int cmd;
    float x, y, z;
    float u, v;
    unsigned int color;
    unsigned int offset;
} TaVertex;

typedef struct {
    unsigned int word[8];
} TaHeader;

#define QACR0 (*(unsigned int *)0xFF000038)
#define QACR1 (*(unsigned int *)0xFF00003C)

extern unsigned int *g_vertex_buffer_desc;

void menu_refresh_unlocked_items(void)
{
    unsigned int i;

    for (i = 0; i < 13; i++) {
        int n = g_menu_unlock_items[i];

        if (save_is_extra_mode_unlocked(g_menu_unlock_modes[i])) {
            g_main_menu_items[n].visible = 1;
            if (save_is_mode_seen(g_menu_unlock_modes[i]) == 0)
                g_main_menu_items[n].mark = 2;
            else
                g_main_menu_items[n].mark = 1;
        } else {
            g_main_menu_items[n].visible = 0;
            g_main_menu_items[n].mark = 0;
        }
    }
    if (save_count_cleared_characters() <= 0 && g_main_menu_item_extra->mark != 0) {
        g_main_menu_items[19].visible = 1;
        g_main_menu_items[19].mark = 0;
    }
}

void menu_draw_center_glow(Box *b, unsigned int color, register float t)
{
    float xm;
    register float ym, x1, y1;
    register unsigned int cmd;
    register TaVertex *h;
    register unsigned int a;
    TaVertex *q;
    register unsigned int *pos;
    register unsigned int half;
    register unsigned int zero;

    xm = b->x + b->w / 2.0f * (t + 1.0f);
    ym = b->y + b->h / 2.0f;
    x1 = b->x;
    y1 = b->y;
    y1 += b->h;
    x1 += b->w;
    pos = &g_vertex_buffer_desc[2];
    QACR0 = QACR1 = *pos >> 24;
    zero = 0;
    cmd = 0xE0000000;
    h = (TaVertex *)((*pos & 0x3FFFFFF) | cmd);
    ((TaHeader *)h)->word[0] = 0x80840002;
    ((TaHeader *)h)->word[1] = 0xC8000000;
    ((TaHeader *)h)->word[2] = 0x849000C0;
    ((TaHeader *)h)->word[3] = zero;
    prefetch((void *)h);
    h++;
    q = h;
    h++;
    q->cmd = h->cmd = cmd;
    q->z = h->z = b->z;
    q->x = b->x;
    q->y = b->y;
    q->color = zero;
    prefetch(q);
    q++;
    q->x = b->x;
    q->y = ym;
    half = color >> 2;
    q->color = half;
    prefetch(q);
    q++;
    q->x = xm;
    q->y = b->y;
    q->color = half;
    prefetch(q);
    q++;
    q->x = xm;
    q->y = ym;
    q->color = color;
    prefetch(q);
    q++;
    q->x = x1;
    q->y = b->y;
    q->color = zero;
    prefetch(q);
    q++;
    q->cmd = 0xF0000000;
    q->x = x1;
    q->y = ym;
    q->color = half;
    prefetch(q);
    q++;
    q->cmd = (q + 1)->cmd = cmd;
    q->x = b->x;
    q->y = ym;
    q->color = half;
    prefetch(q);
    q++;
    q->x = b->x;
    q->y = y1;
    q->color = zero;
    prefetch(q);
    q++;
    q->x = xm;
    q->y = ym;
    q->color = color;
    prefetch(q);
    q++;
    q->x = xm;
    q->y = y1;
    q->color = color;
    prefetch(q);
    q++;
    q->x = x1;
    q->y = ym;
    q->color = half;
    prefetch(q);
    q++;
    q->cmd = 0xF0000000;
    q->x = x1;
    q->y = y1;
    q->color = zero;
    prefetch(q);
    q++;
    a = 0xFC000000;
    a &= *pos;
    a |= (unsigned int)q & 0x3FFFFFF;
    *pos = a;
}

typedef struct {
    unsigned int c[4];
} BoxColors;


extern BoxColors g_menu_window_edge_colors_top;
extern BoxColors g_menu_window_edge_colors_bottom;
extern void menu_draw_rounded_outline(Box *b, float r, unsigned int color);
extern void menu_draw_rounded_box(Box *b, float r, unsigned int color);
extern void render_gradient_box(Box *box, unsigned int *color, int a, int b);


void menu_draw_title_glow(Box *b, unsigned int color, float t)
{
    float xm;
    register float ym;
    register float x1;
    float y1;
    unsigned int cmd;
    TaVertex *h;
    register unsigned int a;
    TaVertex *q;
    unsigned int *pos;
    register unsigned int half;

    xm = b->x + b->w / 2.0f * (t + 1.0f);
    ym = b->y + b->h / 2.0f;
    x1 = b->x;
    x1 += b->w;
    y1 = b->y;
    y1 += b->h;
    pos = &g_vertex_buffer_desc[2];
    QACR0 = QACR1 = *pos >> 24;
    cmd = 0xE0000000;
    h = (TaVertex *)((*pos & 0x3FFFFFF) | cmd);
    ((TaHeader *)h)->word[0] = 0x80840002;
    ((TaHeader *)h)->word[1] = 0xC8000000;
    ((TaHeader *)h)->word[2] = 0x949000C0;
    ((TaHeader *)h)->word[3] = 0;
    prefetch((void *)h);
    h++;
    q = (TaVertex *)h;
    q->cmd = (q + 1)->cmd = cmd;
    q->z = (q + 1)->z = b->z;
    q->x = b->x;
    q->y = b->y;
    half = color >> 2;
    q->color = half;
    prefetch(q);
    q++;
    q->x = b->x;
    q->y = ym;
    q->color = half;
    prefetch(q);
    q++;
    q->x = xm;
    q->y = b->y;
    q->color = color;
    prefetch(q);
    q++;
    q->x = xm;
    q->y = ym;
    q->color = color;
    prefetch(q);
    q++;
    q->x = x1;
    q->y = b->y;
    q->color = half;
    prefetch(q);
    q++;
    q->cmd = 0xF0000000;
    q->x = x1;
    q->y = ym;
    q->color = half;
    prefetch(q);
    q++;
    q->cmd = (q + 1)->cmd = cmd;
    q->x = b->x;
    q->y = ym;
    q->color = half;
    prefetch(q);
    q++;
    q->x = b->x;
    q->y = y1;
    q->color = half;
    prefetch(q);
    q++;
    q->x = xm;
    q->y = ym;
    q->color = color;
    prefetch(q);
    q++;
    q->x = xm;
    q->y = y1;
    q->color = color;
    prefetch(q);
    q++;
    q->x = x1;
    q->y = ym;
    q->color = half;
    prefetch(q);
    q++;
    q->cmd = 0xF0000000;
    q->x = x1;
    q->y = y1;
    q->color = half;
    prefetch(q);
    q++;
    a = 0xFC000000;
    a &= *pos;
    a |= (unsigned int)q & 0x3FFFFFF;
    *pos = a;
}

void menu_draw_window(float t, float z)
{
    Box b;
    BoxColors c1;
    BoxColors c2;
    float d;
    unsigned int col = 0xFF637393;

    b.x = 320.0f - t * 200.0f;
    b.y = -(d = t * 49.0f) + 278.0f;
    b.w = t * 400.0f;
    b.h = t * 98.0f + 26.0f;
    b.z = z + 0.5f;
    menu_draw_rounded_outline(&b, 10.0f, col);
    b.x++;
    b.y++;
    b.w -= 2.0f;
    b.h -= 2.0f;
    menu_draw_rounded_box(&b, 10.0f, 0xE0000000);
    c1 = g_menu_window_edge_colors_top;
    c2 = g_menu_window_edge_colors_bottom;
    b.x += 10.0f;
    b.w -= 15.0f;
    b.y = 304.0f - d;
    b.h -= 25.0f;
    b.h /= 2.0f;
    b.z = 100.0f;
    render_gradient_box(&b, c1.c, 2, 0xC000000);
    b.y += b.h;
    render_gradient_box(&b, c2.c, 2, 0xC000000);
}

typedef struct {
    short type;
    short next;
    short id;
    short unk_06;
    char *help;
    char *name;
} Entry;

typedef struct {
    int count;
    int parent;
    int parent_sel;
    Entry *entries;
    char *title;
} Menu;

void menu_collect_visible_items(int *out, Menu *l, int i, int total, int half) {
    int n = half;
    int j = i;
    int k;
    Entry *e = l->entries;
    for (;;) {
        k = j % l->count;
        if (g_main_menu_items[e[k].id].visible == 1) {
            out[n] = k;
            if (n == 0)
                break;
            n--;
        }
        j--;
        if (j < 0)
            j = l->count - 1;
    }
    i++;
    n = half + 1;
    for (;;) {
        if (i >= l->count)
            i = 0;
        k = i % l->count;
        if (g_main_menu_items[e[k].id].visible == 1) {
            out[n] = k;
            if (n == (total - 1))
                break;
            n++;
        }
        i = i + 1;
    }
}

typedef struct {
    int menu;
    int sel;
    float scroll;
    float angle;
    float t;
    int time;
    int mode;
    int count;
    int dir;
    int pad;
    int state;
    int unk_2C;
    int start_param;
    int dialog;
} MenuWork;

typedef struct {
    int state;
    int unk_04;
} Result;

typedef union {
    unsigned int word;
    unsigned char b[4];
} PrintColor;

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
    char unk_00[0x30];
} HelpText;

typedef struct {
    unsigned short held;
    unsigned short trigger;
    unsigned short unk_04;
    unsigned short repeat;
    char unk_08[0x86DC - 0x08];
} Pad;

extern struct { short visible, mark; } g_main_menu_item_last;
extern MenuWork *g_main_menu_state;
extern Menu g_main_menu_pages[];
extern Box g_menu_list_title_box;
extern Box g_menu_list_cursor_shadow_box;
extern Box g_menu_list_cursor_box;
extern char g_menu_list_text_style[];
extern char g_menu_list_depth_style[];
extern char g_menu_list_title_fmt[];
extern char g_menu_list_shadow_text_style[];
extern char g_menu_list_new_mark_style[];
extern char g_menu_list_new_mark_text[];
extern char g_menu_list_restore_style[];
extern char g_menu_list_locked_alpha_fmt[];
extern char g_menu_list_argb_fmt[];
extern char g_menu_list_cursor_glyph_text[];
extern char g_menu_list_help_style[];
extern PrintColor g_text_state;
extern int g_system_tick;
extern int g_system_language;
extern int g_menu_list_state;
extern short g_menu_help_hidden;
extern char *g_menu_need_pad_messages[];
extern char *g_menu_need_clear_messages[];
extern char *g_menu_unavailable_messages[];
extern int g_menu_locked_dialog[];
extern Pad g_fighters_pad[];
extern int g_help_text_enabled;
extern int g_render_scratch;
extern int g_system_menu_start_param;
extern HelpText g_main_menu_help[];
extern HelpState g_help_state;
extern void text_printf(char *fmt, ...);
extern void text_set_alpha(unsigned int a, int b);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void text_set_spacing(int font);
extern void text_set_position(float x, float y);
extern float text_measure(char *text, ...);
extern void kmSetUserClipping(unsigned int **p, int a, int x0, int y0, int x1, int y1);
extern int menu_window_open(int *table, int a, int b, int parent);
extern void menu_window_free(int id);
extern Result menu_window_update(int id, float z);
extern void scroll_reset(void);
extern void menu_load_title_background(void);
extern void help_init(void);
extern void help_draw(HelpText *p, int a);
extern int input_count_connected_pads(void);
extern void sound_play_se(int a, int b, int c, int d);
extern float math_sin_turns(float t);
extern void save_mark_mode_seen(int id);

void menu_draw_list(Menu *m, int sel, float t)
{
    Entry *e;
    float x;
    float y;
    float cy;
    float step;
    int n;
    int i;
    int id;
    int state;
    MenuWork *w;

    if (t == 1.0f) {
        Box b;

        b = g_menu_list_title_box;
        text_printf(g_menu_list_text_style, 1, 1, 1.0f);
        text_printf(g_menu_list_depth_style, 255, 0.1f);
        text_set_alpha(0x0C000000, 255);
        text_printf_centered(320.0f, 231.0f, g_menu_list_title_fmt, m->title);
        text_set_alpha(0x94000000, 255);
        if (m->parent == -1)
            menu_draw_title_glow(&b, 0xF070D0C0, 0.0f);
        else
            menu_draw_title_glow(&b, 0xF030F090, 0.0f);
    }
    menu_draw_window(t, 0.0f);
    if (t == 1.0f) {
        int idx[6];

        x = 320.0f;
        y = 242.0f;
        step = 26.0f;
        n = 6;
        e = m->entries;
        menu_collect_visible_items(&idx[0], m, sel, 6, 2);
        kmSetUserClipping(&g_vertex_buffer_desc, 2, 4, 8, 15, 10);
        {
            Box c;

            c = g_menu_list_cursor_shadow_box;
            w = g_main_menu_state;
            switch (w->mode) {
            case 0:
                menu_draw_center_glow(&c, 0x80404040, -(w->angle * 1.0f));
                break;
            case 1:
                menu_draw_center_glow(&c, 0x20202020, 0.0f);
                break;
            }
        }
        {
            float skew;
            float slope;
            char *s;

            cy = y + g_main_menu_state->scroll;
            skew = -(g_main_menu_state->angle * 800.0f) / 98.0f * 0.1f;
            slope = 0.3f;
            text_printf(g_menu_list_shadow_text_style, 1, 1, 1.5f);
            text_printf(g_menu_list_depth_style, 16, 0.2f);
            text_set_spacing(2);
            cy += 52.0f;
            s = e[idx[2]].name;
            g_text_state.b[3] = 4;
            text_printf_centered(x - skew * (cy + -304.0f), cy + slope * (cy + -304.0f), s);
        }
        cy = y + g_main_menu_state->scroll;
        text_printf(g_menu_list_text_style, 1, 1, 1.0f);
        for (i = 0; i < n; i++) {
            char *s = e[idx[i]].name;

            text_set_spacing(7);
            if (g_main_menu_items[e[idx[i]].id].mark == 2) {
                float tw = text_measure(s);

                int f = g_system_tick % 7;

                text_printf(g_menu_list_new_mark_style, f, 0.7f, 1.0f, 100.0f, 255);
                g_text_state.b[3] = 4;
                text_printf_centered(x - tw / 2.0f + -16.0f, cy, g_menu_list_new_mark_text);
                text_set_spacing((g_system_tick + 3) % 7);
            }
            text_printf(g_menu_list_depth_style, 255, 0.1f);
            text_printf(g_menu_list_restore_style, 1.0f, 1.0f);
            if (g_main_menu_items[e[idx[i]].id].mark == 0)
                text_printf(g_menu_list_locked_alpha_fmt, 96);
            else
                text_printf(g_menu_list_argb_fmt, e[idx[i]].help);
            g_text_state.b[3] = 4;
            text_printf_centered(x, cy, s);
            if (0) /* SHC regalloc barrier */
                text_printf(idx);
            cy += step;
        }
        g_text_state.b[3] = 4;
        text_printf_centered(320.0f, 280.0f, g_menu_list_cursor_glyph_text);
        id = e[idx[2]].id;
        state = g_menu_list_state;
        w = g_main_menu_state;
        if (g_main_menu_items[id].mark == 0) {
            if (state == 0) {
                w->dialog = menu_window_open(g_menu_locked_dialog, 0, -1, 0);
                g_menu_list_state = 1;
                g_menu_help_hidden = 1;
            } else {
                Result r;

                r = menu_window_update(w->dialog, 1000.0f);
                if (r.state == 2) {
                    char **tbl;
                    char *s;
                    int l;
                    float tw;

                    if (id == 1)
                        tbl = g_menu_need_pad_messages;
                    else if (id == 19)
                        tbl = g_menu_need_clear_messages;
                    else
                        tbl = g_menu_unavailable_messages;
                    text_printf(g_menu_list_help_style, 1100.0f, 7);
                    l = g_system_language - 1;
                    if (l < 0 || l > 3)
                        l = 0;
                    s = tbl[l];
                    tw = text_measure(s);
                    text_set_position(320.0f - tw * 0.5f, 368.0f);
                    text_printf(s);
                    text_printf(g_menu_list_restore_style, 1.0f, 1.0f);
                }
            }
        } else if (state == 1) {
            menu_window_free(w->dialog);
            g_menu_list_state = 0;
            g_menu_help_hidden = 0;
        }
        {
            Box c;

            c = g_menu_list_cursor_box;
            switch (g_main_menu_state->mode) {
            case 0:
                menu_draw_center_glow(&c, 0xE0808000, g_main_menu_state->angle);
                break;
            case 1:
                menu_draw_center_glow(&c, 0x20202000, 0.0f);
                break;
            }
        }
    }
}

void menu_init_main(int reset)
{
    HelpState *f;

    if (reset) {
        scroll_reset();
        menu_load_title_background();
    }
    g_main_menu_state->menu = 0;
    g_main_menu_state->sel = 0;
    g_main_menu_state->scroll = 0.0f;
    g_main_menu_state->mode = 0;
    g_main_menu_state->count = 0;
    g_main_menu_state->state = 0;
    g_main_menu_state->time = 0;
    g_main_menu_state->t = 1.0f;
    g_main_menu_state->start_param = g_system_menu_start_param;
    g_main_menu_state->unk_2C = 0;
    g_main_menu_item_last.visible = g_main_menu_item_last.mark = 0;
    g_menu_list_state = 0;
    menu_refresh_unlocked_items();
    help_init();
    f = &g_help_state;
    f->color = 0xA0000000;
    f->y = 360.0f;
    f->hidden = 0;
}

int menu_update_main(int active)
{
    int i;
    int dir;
    Entry *e;
    MenuWork *w;
    Menu *m = &g_main_menu_pages[g_main_menu_state->menu];

    if (input_count_connected_pads() >= 2) {
        if (g_main_menu_state->state == 0)
            g_main_menu_items[1].mark = save_is_mode_seen(3) == 0 ? 2 : 1;
    } else {
        g_main_menu_items[1].mark = 0;
    }
    if (active && g_main_menu_state->state == 0) {
        switch (g_main_menu_state->mode) {
        case 0:
            e = m->entries;
            for (i = 0; i < 2; i++) {
                Pad *p = &g_fighters_pad[i];

                if (p->trigger & 0x8340) {
                    switch (e[g_main_menu_state->sel].type) {
                    case 1:
                        if (g_main_menu_items[e[g_main_menu_state->sel].id].mark) {
                            g_main_menu_state->state = 1;
                            g_main_menu_state->pad = i;
                            sound_play_se(3, i + 37, 0, i + 5);
                            i = 3;
                        }
                        break;
                    case 2:
                        if (g_main_menu_items[e[g_main_menu_state->sel].id].mark) {
                            sound_play_se(3, i + 37, 0, i + 5);
                            g_main_menu_state->mode = 3;
                            g_main_menu_state->t = 0.99f;
                            g_main_menu_state->menu = e[g_main_menu_state->sel].next;
                            g_main_menu_state->sel = m->parent_sel;
                            i = 3;
                        }
                        break;
                    case 3:
                        if (g_main_menu_items[e[g_main_menu_state->sel].id].mark) {
                        }
                        break;
                    }
                } else if (p->trigger & 0x20) {
                    if (m->parent != -1) {
                        sound_play_se(3, 49, 0, -1);
                        g_main_menu_state->menu = m->parent;
                        g_main_menu_state->sel = m->parent_sel;
                        g_main_menu_state->mode = 3;
                        g_main_menu_state->t = 0.99f;
                        i = 3;
                    }
                } else {
                    dir = ((p->repeat & 0x1000) != 0) - ((p->repeat & 0x2000) != 0);
                    if (dir) {
                        g_main_menu_state->mode = 1;
                        g_main_menu_state->count = 0;
                        g_main_menu_state->dir = dir;
                        sound_play_se(3, i + 35, 0, i + 3);
                    }
                }
            }
            g_main_menu_state->time++;
            g_main_menu_state->angle = math_sin_turns(g_main_menu_state->time / 180.0f) * 0.4f;
            break;
        case 1:
            e = m->entries;
            g_main_menu_state->count++;
            g_main_menu_state->scroll -= g_main_menu_state->dir * 4.0f;
            if (g_main_menu_state->count > 6) {
                g_main_menu_state->mode = 0;
                do {
                    g_main_menu_state->sel += g_main_menu_state->dir;
                    if (g_main_menu_state->sel < 0)
                        g_main_menu_state->sel = m->count - 1;
                    if (g_main_menu_state->sel >= m->count)
                        g_main_menu_state->sel = 0;
                } while (g_main_menu_items[e[g_main_menu_state->sel].id].visible != 1);
                if (0) /* SHC regalloc barrier */
                    g_main_menu_state->scroll = 0.0f;
                g_main_menu_state->scroll = 0.0f;
            }
            break;
        case 2:
            g_main_menu_state->t += 0.1f;
            if (g_main_menu_state->t >= 1.0f) {
                g_main_menu_state->t = 1.0f;
                g_main_menu_state->mode = 0;
            }
            break;
        case 3:
            g_main_menu_state->t -= 0.1f;
            if (g_main_menu_state->t <= 0.0f) {
                g_main_menu_state->t = 0.0f;
                g_main_menu_state->mode = 2;
            }
            break;
        }
    }
    menu_draw_list(&g_main_menu_pages[g_main_menu_state->menu], g_main_menu_state->sel, g_main_menu_state->t);
    if (g_help_text_enabled != 0 && g_main_menu_state->t == 1.0f) {
        Entry *q = m->entries;
        int id;

        q += g_main_menu_state->sel;
        id = q->id;
        help_draw(&g_main_menu_help[id], g_render_scratch);
    }
    switch (g_main_menu_state->state) {
    case 0:
        return 0;
    case 1:
        {
            int id;

            g_main_menu_state->state++;
            id = m->entries[g_main_menu_state->sel].id;
            for (i = 0; i < 13; i++) {
                if (id == g_menu_unlock_items[i])
                    save_mark_mode_seen(g_menu_unlock_modes[i]);
            }
            return m->entries[g_main_menu_state->sel].next;
        }
    default:
        if (g_main_menu_state->state > 30)
            return 19;
        g_main_menu_state->state++;
        return 18;
    }
}
