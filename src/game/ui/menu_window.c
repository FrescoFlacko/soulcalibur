/* @unit 8c0f5ae0-8c0f6da0 @data 8c137660-8c137700 @fill NOP:00 -round=zero -speed */
/* Debug menus: a table of 16 open windows, each a child of another. */
#include "game/select.h"

#define PAD_DECIDE 0x0240

typedef struct {
    int type;
    void *data;
    char *text;
    char *help;
    int enabled;
    int flags;
} MenuItem;

typedef struct {
    char *title;
    int count;
    MenuItem *items;
    float x;
    float y;
    float width;
    float height;
    void (*opened)(int id);
    void (*draw)(int id);
    int centered;
    unsigned int color;
    int unk_2C;
    int flags;
    int hidden;
} Menu;

typedef struct {
    int state;
    float open_scale;
    int cursor;
    Menu *menu;
    int child;
    int parent;
    Pad *pad;
    float z;
    int flags;
} MenuSlot;

typedef struct {
    Menu *menu;
    int cursor;
    int hide_parent;
} MenuLink;

typedef struct {
    int *value;
    int option;
    int min;
    int max;
    int step;
} MenuValue;

typedef struct {
    int unk_00;
    int unk_04;
} MenuList;

typedef struct {
    void (*func)(int id);
} MenuCall;

typedef struct {
    int side;
} MenuPad;

typedef struct {
    float x, y;
    float w, h;
    float z;
} Box;

typedef union {
    unsigned int i;
    unsigned char b[4];
} Color;

typedef struct {
    int *value;
    float x;
    int min;
    int max;
    int unk_10;
    int initial;
} MenuNumber;

typedef struct {
    int *value;
    float x;
    int count;
    int initial;
    char **names;
} MenuChoice;

typedef struct {
    char *name;
    int unk_04;
    int current;
} Setting;

typedef struct {
    float x;
    Setting *setting;
} MenuSetting;

typedef struct {
    float skip;
    float step;
} MenuSpace;

typedef struct {
    int state;
    int cursor;
} MenuResult;

extern MenuSlot g_menu_windows[16];
extern MenuPad g_system_pause_player;
extern void text_set_position(float x, float y);
extern void debug_text_print_stub(char *fmt, ...);
extern int option_item_can_step(int a, int d);
extern void option_item_step(int a, int d);
extern void help_reset_delay(void);
extern int g_system_tick;
extern int g_system_paused;
extern int g_help_text_enabled;
extern int g_render_scratch;
extern float math_sin_turns(float angle);
extern void text_printf(char *fmt, ...);
extern void text_set_proportional(int n);
extern float text_measure(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern char *option_item_get_text(Setting *s);
extern int option_item_is_default(Setting *s);
extern void menu_draw_rounded_box(Box *b, float r, unsigned int color);
extern void menu_draw_gradient_box(Box *b, float r, unsigned int *col, int *round);
extern void menu_draw_gradient_box_opaque(Box *b, float r, unsigned int *col, int *round);
extern void help_draw(int text, int a);

MenuSlot *menu_window_get(int id);
int menu_window_open(Menu *menu, int a, int parent, Pad *pad);
void menu_window_start_hide(int id);
void menu_window_close(int id);

void menu_window_clear(int id)
{
    MenuSlot *p = &g_menu_windows[id];

    p->state = 0;
    p->open_scale = 0.0f;
    p->cursor = 0;
    p->menu = 0;
    p->child = -1;
    p->parent = -1;
    p->flags = 0;
}

int menu_window_handle_item(int id, MenuItem *item, Pad *pad)
{
    int used = 0;

    switch (item->type) {
    case 1:
        if (pad->trigger & PAD_DECIDE) {
            MenuLink *l = item->data;
            int n;

            used = 1;
            n = menu_window_open(l->menu, l->cursor, id, pad);
            if (n == -1)
                return 0;
            if (l->hide_parent)
                menu_window_start_hide(id);
            else
                g_menu_windows[id].state = 3;
            g_menu_windows[id].child = n;
        }
        break;
    case 2:
        if (pad->trigger & PAD_DECIDE) {
            menu_window_close(id);
            used = 1;
        }
        break;
    case 3: {
        int b = pad->repeat;
        int d = ((b & PAD_RIGHT) != 0) - ((b & PAD_LEFT) != 0);

        if (d) {
            MenuValue *m = item->data;
            int o = *m->value;
            int v = o + d * m->step;

            if (v >= m->min && v <= m->max)
                *m->value += d * m->step;
        }
    }
    case 4: {
        int d = ((pad->repeat & PAD_RIGHT) != 0) - ((pad->repeat & PAD_LEFT) != 0);

        if (d) {
            MenuValue *m = item->data;
            int o = *m->value;
            int v = o + d;

            if (v >= 0 && v < m->min)
                *m->value += d;
        }
        break;
    }
    case 5:
        break;
    case 8:
        break;
    case 6: {
        int d = ((pad->repeat & PAD_RIGHT) != 0) - ((pad->repeat & PAD_LEFT) != 0);
        int e = d;

        if (e) {
            MenuList *m = item->data;

            if (option_item_can_step(m->unk_04, d)) {
                int q = g_system_pause_player.side + 3;

                sound_play_se(3, g_system_pause_player.side + 35, 0, q);
            }
            option_item_step(m->unk_04, d);
        }
        break;
    }
    case 7:
        if (pad->trigger & PAD_DECIDE) {
            MenuCall *c = item->data;

            used = 1;
            c->func(id);
        }
        break;
    }
    return used;
}

void menu_window_debug_dump(void)
{
    int i;

    text_set_position(50.0f, 50.0f);
    debug_text_print_stub("hd|state|line|ch|pr|kr");
    for (i = 0; i < 16; i++) {
        MenuSlot *p = &g_menu_windows[i];

        text_set_position(50.0f, i * 15 + 65);
        debug_text_print_stub("%2d|%5d|%4d|%2d|%2d|%2x", i, p->state, p->cursor, p->child, p->parent, p->flags);
    }
}

MenuSlot *menu_window_get(int id)
{
    return &g_menu_windows[id];
}

void menu_window_clear_all(void)
{
    int i;

    for (i = 0; i < 16; i++)
        menu_window_clear(i);
}

int menu_window_open(Menu *menu, int a, int parent, Pad *pad)
{
    int n;
    int i;
    MenuSlot *p;

    help_reset_delay();
    n = -1;
    for (i = 0; i < 16; i++) {
        if (g_menu_windows[i].state == 0) {
            n = i;
            break;
        }
    }
    if (n == -1)
        return -1;
    p = &g_menu_windows[n];
    menu_window_clear(n);
    p->state = 1;
    p->menu = menu;
    p->cursor = a;
    p->parent = parent;
    p->pad = pad;
    if (p->parent == -2)
        p->flags |= 1;
    if (p->parent >= 0) {
        MenuSlot *q = &g_menu_windows[p->parent];

        q->child = n;
    }
    if (menu->count < 0) {
        for (i = 0;; i++) {
            MenuItem *item = &menu->items[i];

            if (!item->type)
                break;
        }
        menu->count = i;
    }
    if (menu->height < 0.0f) {
        if (menu->title)
            menu->height = (menu->count + 1) * 20.0f + 30.0f;
        else
            menu->height = menu->count * 20.0f + 20.0f;
    }
    if (menu->opened)
        menu->opened(n);
    sound_play_se(3, 47, 0, -1);
    return n;
}

void menu_window_free(int id)
{
    if (id >= 0) {
        MenuSlot *p = &g_menu_windows[id];
        int a;

        if (p->child >= 0)
            menu_window_free(p->child);
        a = p->cursor;
        menu_window_clear(id);
        p->cursor = a;
    }
}

void menu_window_start_hide(int id)
{
    if (id >= 0) {
        MenuSlot *p = &g_menu_windows[id];

        p->state = 5;
    }
}

void menu_window_close(int id)
{
    if (id >= 0) {
        MenuSlot *p = (MenuSlot *)((char *)g_menu_windows + id * sizeof(MenuSlot));

        if (p->child != -1)
            menu_window_close(p->child);
        g_menu_windows[id].state = 4;
        if (p->state == 2 || p->state == 3)
            sound_play_se(3, 48, 0, -1);
        help_reset_delay();
    }
}

void menu_window_resume(int id)
{
    if (id >= 0) {
        MenuSlot *p = &g_menu_windows[id];

        if (p->open_scale >= 1.0f)
            p->state = 2;
        else
            p->state = 1;
    }
}

void menu_window_draw(int id, float z)
{
    int selected;
    MenuItem *item;
    float ay;
    Menu *m;
    float py;
    float px;
    float z2;
    float y;
    int left;
    unsigned int color2;
    float off;
    MenuSlot *p;
    float step;
    float w;
    float half;
    int right;
    float cx;
    int value;
    unsigned int color;
    float tx;
    float z5;
    int i;
    char **names;

    if (id < 0)
        return;
    p = &g_menu_windows[id];
    m = p->menu;
    text_set_proportional(1);
    {
        unsigned int c[9];
        int round[4] = {1, 1, 1, 1};
        Box b;
        Color dark;
        float x0, y0;

        dark.i = m->color;
        c[8] = m->color;
        dark.b[2] >>= 2;
        dark.b[1] >>= 2;
        dark.b[0] >>= 2;
        c[4] = c[5] = c[6] = c[7] = dark.i;
        c[1] = 0xFFE0E0E0;
        c[3] = 0xFFD0D0D0;
        c[0] = c[2] = 0xFF808080;
        { float hw = m->width / 2.0f; x0 = m->x + hw;
        y0 = m->y + m->height / 2.0f;
        b.x = x0 - hw * p->open_scale;
        b.y = y0 - m->height / 2.0f * p->open_scale; }
        b.w = m->width * p->open_scale;
        b.h = m->height * p->open_scale;
        b.z = z;
        if (m->flags & 1)
            menu_draw_gradient_box(&b, 8.0f, c, round);
        else
            menu_draw_gradient_box_opaque(&b, 8.0f, c, round);
    }
    y = m->y + 15.0f;
    if ((z2 = z + 10.0f, p->state == 2 || p->state == 3) && m->title) {
        px = m->x + m->width / 2.0f;
        py = y;
        text_printf("$s#Z#B#c", z2, 255, 0);
        text_printf_centered(px, py, "<< %s >>", m->title);
        y += 30.0f;
    }
    if (m->count <= 0) {
        text_set_proportional(0);
        return;
    }
    if (p->state == 2 || p->state == 3) {
        int t;

        cx = m->x + m->width / 2.0f;
        value = 0;
        if (g_system_paused == -1)
            t = 4;
        else
            t = g_system_tick;
        z2 = z + 10.0f;
        text_printf("$s#Z#B#c", z2, 255, 7);
        z5 = z + 5.0f;
        for (i = 0; i < m->count; i++) {
            selected = 0;
            left = 0;
            right = 0;
            step = 20.0f;
            text_printf("#B", 255);
            item = &m->items[i];
            switch (item->enabled) {
            case -1:
                if (i == p->cursor) {
                    selected = 1;
                    color = 0xFFE8E800;
                } else
                    color = 0xFFF000F0;
                break;
            case 0:
                color = 0xFF808080;
                break;
            case 1:
                if (i != p->cursor)
                    color = 0xFFE8E8E8;
                else {
                    selected = 1;
                    color = 0xFFE8E800;
                }
                break;
            }
            if (selected && (p->flags & 4)) {
                if (g_system_tick % 16 >= 8)
                    color = 0xFF10E010;
            }
            text_printf("#C", color);
            switch (item->type) {
            case 1:
            case 2:
            case 5:
            case 7:
                if (m->centered)
                    text_printf_centered(cx, y, "%s", item->text);
                else {
                    text_set_position(m->x + 20.0f, y);
                    text_printf("%s", item->text);
                }
                break;
            case 3: {
                MenuNumber *v = item->data;
                int n;

                n = *v->value;
                value = n;
                if (v->initial == n)
                    color2 = 0xFF20D0E0;
                else
                    color2 = color;
                if (m->centered)
                    text_printf_centered(cx, y, "%s #C%d", item->text, color2, *v->value);
                else {
                    text_set_position(m->x + 20.0f, y);
                    text_printf("%s", item->text);
                    text_printf_centered(m->x + m->width * v->x, y, "#C%d", color2, *v->value);
                    if (selected) {
                        w = text_measure("%d", *v->value);
                        tx = m->x + m->width * v->x;
                        if (*v->value + 1 <= v->max)
                            right = 1;
                        if (*v->value - 1 >= v->min)
                            left = 1;
                    }
                }
                break;
            }
            case 4: {
                MenuChoice *v = item->data;
                int n = *v->value;
                char **names = v->names;

                value = n;
                text_set_position(m->x + 20.0f, y);
                text_printf("%s", item->text);
                if (v->initial == *v->value)
                    color2 = 0xFF20D0E0;
                else
                    color2 = color;
                text_printf_centered(m->x + m->width * v->x, y, "%s", names[n]);
                if (selected) {
                    w = text_measure("%s", names[n]);
                    tx = m->x + m->width * v->x;
                    if (*v->value + 1 < v->count)
                        right = 1;
                    if (*v->value - 1 >= 0)
                        left = 1;
                }
                break;
            }
            case 6: {
                MenuSetting *v = item->data;
                char *s;
                int n;

                value = v->setting->current;
                text_set_position(m->x + 20.0f, y);
                text_printf("%s", v->setting->name);
                if (option_item_is_default(v->setting))
                    color2 = 0xFF20D0E0;
                else
                    color2 = color;
                tx = 0.0f;
                s = option_item_get_text(v->setting);
                if (*s == '{') {
        if (0) /* SHC regalloc barrier */ color2 = 0;
                    text_printf_centered(m->x + m->width * v->x + -8.0f, y, "$m#C#s{$s", color2, 1.0f, 0.8f);
                    tx = -8.0f;
                } else
                    text_printf_centered(m->x + m->width * v->x, y, "#C%s", color2, s);
                if (selected) {
                    w = text_measure("%s", option_item_get_text(v->setting));
                    tx += (m->x + m->width * v->x);
                    if (option_item_can_step((int)v->setting, -1))
                        left = 1;
                    if (option_item_can_step((int)v->setting, 1))
                        right = 1;
                }
                break;
            }
            case 8: {
                MenuSpace *v = item->data;

                y += v->skip;
                step = v->step;
                break;
            }
            }
            {
                int t;

                if (g_system_paused != -1)
                    t = g_system_tick;
                else
                    t = 4;
                ay = y + -3.0f;
                off = (t / 8 & 2) * 2;
                half = w / 2.0f;
                if (left)
                    text_printf_centered(tx - off - half + -12.0f, ay, "$m#C<", 0xFFE8E8E8);
                if (right)
                    text_printf_centered((half + off) + tx + 12.0f, ay, "$m#C>", 0xFFE8E8E8);
            }
            text_printf("$s");
            if (selected) {
                Box b;
                Color c;
                int t;

                b.x = m->x + 10.0f;
                b.y = y + -4.0f;
                b.z = z + 5.0f;
                b.w = m->width + -20.0f;
                b.h = step;
                if (g_system_paused != -1)
                    t = g_system_tick;
                else
                    t = 30;
                c.i = 0x80808080;
                c.b[3] = (int)(80.0f - math_sin_turns(t % 60 / 60.0f) * 48.0f);
                if (p->flags & 4) {
                    if (g_system_tick % 16 < 8) {
                        c.b[3] = (int)(80.0f - math_sin_turns(0.5f) * 48.0f);
                        menu_draw_rounded_box(&b, 3.0f, c.i);
                    }
        if (0) /* SHC regalloc barrier */ step = 0.0f;
                } else
                    menu_draw_rounded_box(&b, 3.0f, c.i);
                if (g_help_text_enabled) {
                    int ok = 0;

                    if (p->state != 3)
                        ok = 1;
                    if (ok) {
                        if (item->flags & 1)
                            help_draw((int)item->help + value * 48, g_render_scratch);
                        else
                            help_draw((int)item->help, g_render_scratch);
                    }
                }
            }
            y += step;
        }
    }
    text_set_proportional(0);
}

#pragma inline(menu_hide, menu_show)
static void menu_hide(MenuSlot *p) { p->flags |= 2; }
static void menu_show(MenuSlot *p) { p->flags &= ~2; }

MenuResult menu_window_update(int id, float z)
{
    MenuResult res;

    if (id >= 0) {
        MenuSlot *p = &g_menu_windows[id];
        Menu *m = p->menu;
        int hidden;
        float next;

        p->z = z;
        if (m->hidden || (p->flags & 2))
            hidden = 1;
        else
            hidden = 0;
        next = z + 100.0f;
        switch (p->state) {
        case 0:
            res.state = p->state;
            res.cursor = p->cursor;
            return res;
        case 1:
            if (!hidden)
                menu_window_draw(id, z);
            p->open_scale += 0.1f;
            res.state = p->state;
            res.cursor = p->cursor;
            if (p->open_scale >= 1.0f) {
                p->state = 2;
                p->open_scale = 1.0f;
            }
            help_reset_delay();
            return res;
        case 2:
            if (!hidden)
                menu_window_draw(id, z);
            break;
        case 3:
            if (!hidden)
                menu_window_draw(id, z);
            return menu_window_update(p->child, z + 100.0f);
        case 4:
            if (!hidden)
                menu_window_draw(id, z);
            if (p->child != -1)
                menu_window_update(p->child, z + 100.0f);
            p->open_scale -= 0.1f;
            res.state = p->state;
            res.cursor = p->cursor;
            if (p->open_scale <= 0.0f) {
                menu_window_resume(p->parent);
                menu_window_free(id);
            }
            help_reset_delay();
            return res;
        case 5:
            if (!hidden)
                menu_window_draw(id, z);
            p->open_scale -= 0.1f;
            res.state = p->state;
            res.cursor = p->cursor;
            if (p->open_scale <= 0.0f) {
                p->state = 6;
                p->open_scale = 0.0f;
            }
            help_reset_delay();
            return res;
        case 6:
            res.state = p->state;
            res.cursor = p->cursor;
            return menu_window_update(p->child, z + 100.0f);
        }
        if (m->draw)
            m->draw(id);
        if (p->pad) {
            Pad *pad = p->pad;
            int used = 0;
            int moved = 0;

            if (m->count > 0 && !(p->flags & 2) && p->cursor >= 0) {
                MenuItem *it;
                int n;
                int d = ((pad->repeat & 0x1000) != 0) - ((pad->repeat & 0x2000) != 0);

                if (d) {
                    int q = g_system_pause_player.side + 3;

                    sound_play_se(3, g_system_pause_player.side + 35, 0, q);
                    moved = 1;
                }
        if (0) /* SHC regalloc barrier */ moved++;
                do {
                    if (p->cursor + d < 0) {
                        p->cursor = m->count - 1;
                        d = 0;
                    }
                    if (p->cursor + d >= m->count) {
                        p->cursor = 0;
                        d = 0;
                    }
                    if (p->cursor + d >= 0 && p->cursor + d < m->count)
                        p->cursor += d;
                    n = p->cursor;
                } while (!m->items[n].enabled);
                if (!moved) {
                    it = &m->items[p->cursor];
                    used = menu_window_handle_item(id, it, pad);
                }
            }
            if ((pad->trigger & 0x84) && !used) {
                if (m->flags & 2) {
                    if (!(p->flags & 2))
                        menu_hide(p);
                    else
                        menu_show(p);
                }
            }
            if ((pad->trigger & 0x20) && !(p->flags & 1) && !used) {
                p->state = 4;
                p->cursor = -1;
                if (p->flags & 2)
                    p->flags = ~2 & p->flags;
                sound_play_se(3, 48, 0, -1);
            }
        }
        res.state = p->state;
        res.cursor = p->cursor;
        return res;
    }
}

