/* @unit 8c0f5ae0-8c0f6da0 @data 8c137660-8c137700 @fill NOP:00 -round=zero -speed */
/* Menu windows, as the pause menu, the main menu and the mission map open them: a table of 16, each a child of another. */
#include "game/select.h"
#include "game/sc_ui_defs.h"

#define WINDOW_COUNT 16
#define ROW_HEIGHT 20.0f
#define TITLE_HEIGHT 30.0f
#define TEXT_X 20.0f
#define DEPTH_STEP 100.0f /* a child window stands in front of its parent */
#define TEXT_DEPTH 10.0f
#define BAR_DEPTH 5.0f
#define OPEN_SPEED 0.1f
#define EDGE_COLOR 0xFF808080
#define CHOSEN_BLINK_COLOR 0xFF10E010
#define VALUE_COLOR 0xFF20D0E0
#define BAR_COLOR 0x80808080
#define BAR_ALPHA 80.0f
#define BAR_PULSE 48.0f
#define BAR_CORNER 3.0f
#define BOX_CORNER 8.0f

#define ENTRY_MARKED -1 /* item->enabled: drawn in magenta */
#define ENTRY_DISABLED 0
#define ENTRY_ENABLED 1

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
    MenuSlot *slot = &g_menu_windows[id];

    slot->state = SC_WINDOW_FREE;
    slot->open_scale = 0.0f;
    slot->cursor = 0;
    slot->menu = 0;
    slot->child = -1;
    slot->parent = -1;
    slot->flags = 0;
}

/* Gives the buttons of this frame to the entry under the cursor: opens or closes a window, steps a number, a
 * choice or a game setting, or calls a function. Returns 1 if the entry used the button, so that the window does
 * not act on it as well.
 *
 * A number falls through into the code for a choice, which steps by one within 0 to min - 1. */
int menu_window_handle_item(int id, MenuItem *item, Pad *pad)
{
    int used = 0;

    switch (item->type) {
    case SC_ITEM_OPEN_WINDOW:
        if (pad->trigger & SC_PAD_DECIDE) {
            /* The parent hides, or stays visible behind its child. */
            MenuLink *link = item->data;
            int child;

            used = 1;
            child = menu_window_open(link->menu, link->cursor, id, pad);
            if (child == -1)
                return 0;
            if (link->hide_parent)
                menu_window_start_hide(id);
            else
                g_menu_windows[id].state = SC_WINDOW_IN_CHILD;
            g_menu_windows[id].child = child;
        }
        break;
    case SC_ITEM_CLOSE_WINDOW:
        if (pad->trigger & SC_PAD_DECIDE) {
            menu_window_close(id);
            used = 1;
        }
        break;
    case SC_ITEM_NUMBER: {
        int buttons = pad->repeat;
        int step = ((buttons & SC_PAD_RIGHT) != 0) - ((buttons & SC_PAD_LEFT) != 0);

        if (step) {
            MenuValue *target = item->data;
            int old = *target->value;
            int v = old + step * target->step;

            if (v >= target->min && v <= target->max)
                *target->value += step * target->step;
        }
    }
    case SC_ITEM_CHOICE: {
        int step = ((pad->repeat & SC_PAD_RIGHT) != 0) - ((pad->repeat & SC_PAD_LEFT) != 0);

        if (step) {
            MenuValue *target = item->data;
            int old = *target->value;
            int v = old + step;

            if (v >= 0 && v < target->min)
                *target->value += step;
        }
        break;
    }
    case 5:
        break;
    case 8:
        break;
    case SC_ITEM_SETTING: {
        int step = ((pad->repeat & SC_PAD_RIGHT) != 0) - ((pad->repeat & SC_PAD_LEFT) != 0);
        int changed = step;

        if (changed) {
            MenuList *target = item->data;

            if (option_item_can_step(target->unk_04, step)) {
                int voice = g_system_pause_player.side + SC_SE_VOICE_CURSOR_1P;

                sound_play_se(SC_SE_BANK_MENU, g_system_pause_player.side + SC_SE_CURSOR_1P, 0,
                              voice);
            }
            option_item_step(target->unk_04, step);
        }
        break;
    }
    case SC_ITEM_CALL:
        if (pad->trigger & SC_PAD_DECIDE) {
            MenuCall *call = item->data;

            used = 1;
            call->func(id);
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
    for (i = 0; i < WINDOW_COUNT; i++) {
        MenuSlot *slot = &g_menu_windows[i];

        text_set_position(50.0f, i * 15 + 65);
        debug_text_print_stub("%2d|%5d|%4d|%2d|%2d|%2x", i, slot->state, slot->cursor, slot->child,
                              slot->parent, slot->flags);
    }
}

MenuSlot *menu_window_get(int id)
{
    return &g_menu_windows[id];
}

void menu_window_clear_all(void)
{
    int i;

    for (i = 0; i < WINDOW_COUNT; i++)
        menu_window_clear(i);
}

int menu_window_open(Menu *menu, int cursor, int parent, Pad *pad)
{
    int index;
    int i;
    MenuSlot *slot;

    help_reset_delay();
    index = -1;
    for (i = 0; i < WINDOW_COUNT; i++) {
        if (g_menu_windows[i].state == SC_WINDOW_FREE) {
            index = i;
            break;
        }
    }
    if (index == -1)
        return -1;
    slot = &g_menu_windows[index];
    menu_window_clear(index);
    slot->state = SC_WINDOW_OPENING;
    slot->menu = menu;
    slot->cursor = cursor;
    slot->parent = parent;
    slot->pad = pad;
    if (slot->parent == -2)
        slot->flags |= 1;
    if (slot->parent >= 0) {
        MenuSlot *parent_slot = &g_menu_windows[slot->parent];

        parent_slot->child = index;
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
            menu->height = (menu->count + 1) * ROW_HEIGHT + TITLE_HEIGHT;
        else
            menu->height = menu->count * ROW_HEIGHT + ROW_HEIGHT;
    }
    if (menu->opened)
        menu->opened(index);
    sound_play_se(SC_SE_BANK_MENU, SC_SE_WINDOW_OPEN, 0, SC_SE_VOICE_ANY);
    return index;
}

void menu_window_free(int id)
{
    if (id >= 0) {
        MenuSlot *slot = &g_menu_windows[id];
        int cursor;

        if (slot->child >= 0)
            menu_window_free(slot->child);
        cursor = slot->cursor;
        menu_window_clear(id);
        slot->cursor = cursor;
    }
}

void menu_window_start_hide(int id)
{
    if (id >= 0) {
        MenuSlot *slot = &g_menu_windows[id];

        slot->state = SC_WINDOW_HIDING;
    }
}

void menu_window_close(int id)
{
    if (id >= 0) {
        MenuSlot *slot = (MenuSlot *)((char *)g_menu_windows + id * sizeof(MenuSlot));

        if (slot->child != -1)
            menu_window_close(slot->child);
        g_menu_windows[id].state = SC_WINDOW_CLOSING;
        if (slot->state == SC_WINDOW_ACTIVE || slot->state == SC_WINDOW_IN_CHILD)
            sound_play_se(SC_SE_BANK_MENU, SC_SE_WINDOW_CLOSE, 0, SC_SE_VOICE_ANY);
        help_reset_delay();
    }
}

void menu_window_resume(int id)
{
    if (id >= 0) {
        MenuSlot *slot = &g_menu_windows[id];

        if (slot->open_scale >= 1.0f)
            slot->state = SC_WINDOW_ACTIVE;
        else
            slot->state = SC_WINDOW_OPENING;
    }
}

/* Draws a menu window at depth z: the box, scaled about its centre while it opens or closes, then the title and
 * the entries once it is open.
 *
 * Colours: yellow is the chosen entry, magenta one with enabled == -1, grey a disabled one; a value at its default
 * is light blue. Little arrows beside a value show which way it can still be changed. */
void menu_window_draw(int id, float z)
{
    int selected;
    MenuItem *item;
    float arrow_y;
    Menu *menu;
    float title_y;
    float title_x;
    float text_z;
    float y;
    int left;
    unsigned int color2;
    float offset;
    MenuSlot *slot;
    float step;
    float w;
    float half;
    int right;
    float centre_x;
    int value;
    unsigned int color;
    float value_x;
    float bar_z;
    int i;
    char **names;

    if (id < 0)
        return;
    slot = &g_menu_windows[id];
    menu = slot->menu;
    text_set_proportional(1);
    {
        unsigned int colors[9];
        int round[4] = {1, 1, 1, 1};
        Box box;
        Color dark;
        float center_x, center_y;

        /* The box: the window's colour in the middle, a quarter of it further out, grey edges. */
        dark.i = menu->color;
        colors[8] = menu->color;
        dark.b[2] >>= 2;
        dark.b[1] >>= 2;
        dark.b[0] >>= 2;
        colors[4] = colors[5] = colors[6] = colors[7] = dark.i;
        colors[1] = SC_COLOR_LIGHT_GREY;
        colors[3] = SC_COLOR_GREY;
        colors[0] = colors[2] = EDGE_COLOR;
        {
            float half_width = menu->width / 2.0f;
            center_x = menu->x + half_width;
            center_y = menu->y + menu->height / 2.0f;
            box.x = center_x - half_width * slot->open_scale;
            box.y = center_y - menu->height / 2.0f * slot->open_scale;
        }
        box.w = menu->width * slot->open_scale;
        box.h = menu->height * slot->open_scale;
        box.z = z;
        if (menu->flags & 1)
            menu_draw_gradient_box(&box, BOX_CORNER, colors, round);
        else
            menu_draw_gradient_box_opaque(&box, BOX_CORNER, colors, round);
    }
    y = menu->y + 15.0f;
    if ((text_z = z + TEXT_DEPTH,
         slot->state == SC_WINDOW_ACTIVE || slot->state == SC_WINDOW_IN_CHILD) &&
        menu->title) {
        title_x = menu->x + menu->width / 2.0f;
        title_y = y;
        text_printf("$s#Z#B#c", text_z, 255, 0);
        text_printf_centered(title_x, title_y, "<< %s >>", menu->title);
        y += TITLE_HEIGHT;
    }
    if (menu->count <= 0) {
        text_set_proportional(0);
        return;
    }
    if (slot->state == SC_WINDOW_ACTIVE || slot->state == SC_WINDOW_IN_CHILD) {
        int blink_time;

        centre_x = menu->x + menu->width / 2.0f;
        value = 0;
        if (g_system_paused == -1)
            blink_time = 4;
        else
            blink_time = g_system_tick;
        text_z = z + TEXT_DEPTH;
        text_printf("$s#Z#B#c", text_z, 255, 7);
        bar_z = z + BAR_DEPTH;
        /* The entries. */
        for (i = 0; i < menu->count; i++) {
            selected = 0;
            left = 0;
            right = 0;
            step = ROW_HEIGHT;
            text_printf("#B", 255);
            item = &menu->items[i];
            switch (item->enabled) {
            case ENTRY_MARKED:
                if (i == slot->cursor) {
                    selected = 1;
                    color = SC_COLOR_YELLOW;
                } else
                    color = 0xFFF000F0;
                break;
            case ENTRY_DISABLED:
                color = EDGE_COLOR;
                break;
            case ENTRY_ENABLED:
                if (i != slot->cursor)
                    color = SC_COLOR_WHITE;
                else {
                    selected = 1;
                    color = SC_COLOR_YELLOW;
                }
                break;
            }
            if (selected && (slot->flags & 4)) {
                if (g_system_tick % 16 >= 8)
                    color = CHOSEN_BLINK_COLOR;
            }
            text_printf("#C", color);
            /* The text and, on the right, the value. */
            switch (item->type) {
            case SC_ITEM_OPEN_WINDOW:
            case SC_ITEM_CLOSE_WINDOW:
            case 5:
            case SC_ITEM_CALL:
                if (menu->centered)
                    text_printf_centered(centre_x, y, "%s", item->text);
                else {
                    text_set_position(menu->x + TEXT_X, y);
                    text_printf("%s", item->text);
                }
                break;
            case SC_ITEM_NUMBER: {
                MenuNumber *v = item->data;
                int current;

                current = *v->value;
                value = current;
                if (v->initial == current)
                    color2 = VALUE_COLOR;
                else
                    color2 = color;
                if (menu->centered)
                    text_printf_centered(centre_x, y, "%s #C%d", item->text, color2, *v->value);
                else {
                    text_set_position(menu->x + TEXT_X, y);
                    text_printf("%s", item->text);
                    text_printf_centered(menu->x + menu->width * v->x, y, "#C%d", color2,
                                         *v->value);
                    if (selected) {
                        w = text_measure("%d", *v->value);
                        value_x = menu->x + menu->width * v->x;
                        if (*v->value + 1 <= v->max)
                            right = 1;
                        if (*v->value - 1 >= v->min)
                            left = 1;
                    }
                }
                break;
            }
            case SC_ITEM_CHOICE: {
                MenuChoice *v = item->data;
                int current = *v->value;
                char **names = v->names;

                value = current;
                text_set_position(menu->x + TEXT_X, y);
                text_printf("%s", item->text);
                if (v->initial == *v->value)
                    color2 = VALUE_COLOR;
                else
                    color2 = color;
                text_printf_centered(menu->x + menu->width * v->x, y, "%s", names[current]);
                if (selected) {
                    w = text_measure("%s", names[current]);
                    value_x = menu->x + menu->width * v->x;
                    if (*v->value + 1 < v->count)
                        right = 1;
                    if (*v->value - 1 >= 0)
                        left = 1;
                }
                break;
            }
            case SC_ITEM_SETTING: {
                MenuSetting *v = item->data;
                char *text;
                int unused_value;

                value = v->setting->current;
                text_set_position(menu->x + TEXT_X, y);
                text_printf("%s", v->setting->name);
                if (option_item_is_default(v->setting))
                    color2 = VALUE_COLOR;
                else
                    color2 = color;
                value_x = 0.0f;
                text = option_item_get_text(v->setting);
                if (*text == '{') {
                    if (0) /* SHC regalloc barrier */
                        color2 = 0;
                    text_printf_centered(menu->x + menu->width * v->x + -8.0f, y, "$m#C#s{$s",
                                         color2, 1.0f, 0.8f);
                    value_x = -8.0f;
                } else
                    text_printf_centered(menu->x + menu->width * v->x, y, "#C%s", color2, text);
                if (selected) {
                    w = text_measure("%s", option_item_get_text(v->setting));
                    value_x += (menu->x + menu->width * v->x);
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
                int blink_time;

                if (g_system_paused != -1)
                    blink_time = g_system_tick;
                else
                    blink_time = 4;
                /* The arrows beside the value, moving in and out. */
                arrow_y = y + -3.0f;
                offset = (blink_time / 8 & 2) * 2;
                half = w / 2.0f;
                if (left)
                    text_printf_centered(value_x - offset - half + -12.0f, arrow_y, "$m#C<",
                                         SC_COLOR_WHITE);
                if (right)
                    text_printf_centered((half + offset) + value_x + 12.0f, arrow_y, "$m#C>",
                                         SC_COLOR_WHITE);
            }
            text_printf("$s");
            if (selected) {
                Box box;
                Color mark_color;
                int blink_time;

                /* The pulsing bar behind the chosen entry, and its help text. */
                box.x = menu->x + 10.0f;
                box.y = y + -4.0f;
                box.z = z + BAR_DEPTH;
                box.w = menu->width + -20.0f;
                box.h = step;
                if (g_system_paused != -1)
                    blink_time = g_system_tick;
                else
                    blink_time = 30;
                mark_color.i = BAR_COLOR;
                mark_color.b[3] =
                    (int)(BAR_ALPHA - math_sin_turns(blink_time % 60 / 60.0f) * BAR_PULSE);
                if (slot->flags & 4) {
                    if (g_system_tick % 16 < 8) {
                        mark_color.b[3] = (int)(BAR_ALPHA - math_sin_turns(0.5f) * BAR_PULSE);
                        menu_draw_rounded_box(&box, BAR_CORNER, mark_color.i);
                    }
                    if (0) /* SHC regalloc barrier */
                        step = 0.0f;
                } else
                    menu_draw_rounded_box(&box, BAR_CORNER, mark_color.i);
                if (g_help_text_enabled) {
                    int show_help = 0;

                    if (slot->state != SC_WINDOW_IN_CHILD)
                        show_help = 1;
                    if (show_help) {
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
static void menu_hide(MenuSlot *slot)
{
    slot->flags |= 2;
}
static void menu_show(MenuSlot *slot)
{
    slot->flags &= ~2;
}

/* Runs and draws one frame of a window and, 100 further in front, of its child. The result is the state and cursor
 * of the innermost window; the callers use it to see when a window has closed. */
MenuResult menu_window_update(int id, float z)
{
    MenuResult result;

    if (id >= 0) {
        MenuSlot *slot = &g_menu_windows[id];
        Menu *menu = slot->menu;
        int hidden;
        float next;

        slot->z = z;
        if (menu->hidden || (slot->flags & 2))
            hidden = 1;
        else
            hidden = 0;
        next = z + DEPTH_STEP;
        switch (slot->state) {
        case SC_WINDOW_FREE:
            result.state = slot->state;
            result.cursor = slot->cursor;
            return result;
        case SC_WINDOW_OPENING:
            if (!hidden)
                menu_window_draw(id, z);
            slot->open_scale += OPEN_SPEED;
            result.state = slot->state;
            result.cursor = slot->cursor;
            if (slot->open_scale >= 1.0f) {
                slot->state = SC_WINDOW_ACTIVE;
                slot->open_scale = 1.0f;
            }
            help_reset_delay();
            return result;
        case SC_WINDOW_ACTIVE:
            if (!hidden)
                menu_window_draw(id, z);
            break;
        case SC_WINDOW_IN_CHILD:
            if (!hidden)
                menu_window_draw(id, z);
            return menu_window_update(slot->child, z + DEPTH_STEP);
        case SC_WINDOW_CLOSING:
            if (!hidden)
                menu_window_draw(id, z);
            if (slot->child != -1)
                menu_window_update(slot->child, z + DEPTH_STEP);
            slot->open_scale -= OPEN_SPEED;
            result.state = slot->state;
            result.cursor = slot->cursor;
            if (slot->open_scale <= 0.0f) {
                menu_window_resume(slot->parent);
                menu_window_free(id);
            }
            help_reset_delay();
            return result;
        case SC_WINDOW_HIDING:
            if (!hidden)
                menu_window_draw(id, z);
            slot->open_scale -= OPEN_SPEED;
            result.state = slot->state;
            result.cursor = slot->cursor;
            if (slot->open_scale <= 0.0f) {
                slot->state = SC_WINDOW_HIDDEN;
                slot->open_scale = 0.0f;
            }
            help_reset_delay();
            return result;
        case SC_WINDOW_HIDDEN:
            result.state = slot->state;
            result.cursor = slot->cursor;
            return menu_window_update(slot->child, z + DEPTH_STEP);
        }
        if (menu->draw)
            menu->draw(id);
        if (slot->pad) {
            Pad *pad = slot->pad;
            int used = 0;
            int moved = 0;

            if (menu->count > 0 && !(slot->flags & 2) && slot->cursor >= 0) {
                MenuItem *item;
                int cursor;
                /* Move the cursor, wrapping round and skipping disabled entries. The entry gets the buttons only
                 * if it did not move. */
                int step = ((pad->repeat & SC_PAD_DOWN) != 0) - ((pad->repeat & SC_PAD_UP) != 0);

                if (step) {
                    int voice = g_system_pause_player.side + SC_SE_VOICE_CURSOR_1P;

                    sound_play_se(SC_SE_BANK_MENU, g_system_pause_player.side + SC_SE_CURSOR_1P, 0,
                                  voice);
                    moved = 1;
                }
                if (0) /* SHC regalloc barrier */
                    moved++;
                do {
                    if (slot->cursor + step < 0) {
                        slot->cursor = menu->count - 1;
                        step = 0;
                    }
                    if (slot->cursor + step >= menu->count) {
                        slot->cursor = 0;
                        step = 0;
                    }
                    if (slot->cursor + step >= 0 && slot->cursor + step < menu->count)
                        slot->cursor += step;
                    cursor = slot->cursor;
                } while (!menu->items[cursor].enabled);
                if (!moved) {
                    item = &menu->items[slot->cursor];
                    used = menu_window_handle_item(id, item, pad);
                }
            }
            /* L or Z hides the window to show the picture behind it, if the menu allows that. */
            if ((pad->trigger & (SC_PAD_L | SC_PAD_Z)) && !used) {
                if (menu->flags & 2) {
                    if (!(slot->flags & 2))
                        menu_hide(slot);
                    else
                        menu_show(slot);
                }
            }
            if ((pad->trigger & SC_PAD_CANCEL) && !(slot->flags & 1) && !used) {
                slot->state = SC_WINDOW_CLOSING;
                slot->cursor = -1;
                if (slot->flags & 2)
                    slot->flags = ~2 & slot->flags;
                sound_play_se(SC_SE_BANK_MENU, SC_SE_WINDOW_CLOSE, 0, SC_SE_VOICE_ANY);
            }
        }
        result.state = slot->state;
        result.cursor = slot->cursor;
        return result;
    }
}
