/* @unit 8c0b6f20-8c0b7be0 -round=zero -speed */
/* The option menu: opening it, one frame of it, and drawing its entries. */
#include "game/stage_task.h"
#include "game/menu_item.h"
#include "game/sc_ui_defs.h"

#define FADE_IN_FRAMES 30
#define FADE_OUT_FRAMES 29
#define MENU_DEPTH 1562.5f
#define ARROW_DEPTH 1612.9034f
#define LETTER_WIDTH 14
#define ROW_ALPHA 224
#define CHOSEN_ROW_ALPHA 240
#define CHOSEN_ROW_COLOR 0xFFE0E000
#define OFF_ROW_COLOR 0xFFE01040
#define ARROW_COLOR 0xE0E00000
#define PANEL_COLOR 0xC0008080
#define OUTLINE_COLOR 0xC0808000
#define MODE_ROWS 9
#define MODE_ROW_HEIGHT 13.0f
#define MENU_X 395.0f

#define ENTRY_LABEL 0 /* the kind of an entry; negative when it cannot be chosen */
#define ENTRY_VALUE 1 /* left and right change it */
#define ENTRY_PAGE 2 /* opens a page */

typedef struct {
    int kind; /* 0x00 */
    int unk_04[2];
    int unk_0C;
    int page; /* 0x10 */
    int row;
    void *item; /* 0x18 */
    int value;
} Entry;

typedef struct {
    int count; /* 0x00 */
    int flags;
    float x, y; /* 0x08 */
    Entry *back; /* 0x10 */
    char *title;
    Entry **entries; /* 0x18 */
} Page;

typedef int (*Action)(void);

typedef struct {
    int page; /* 0x00 */
    int row;
    Action first; /* 0x08 */
    Action second;
    int closing; /* 0x10 */
    int unk_14[13];
    int marks[3]; /* 0x48 */
    int text; /* 0x54 */
    int shown;
    int ready; /* 0x5C */
    int unk_60[44];
    int loaded; /* 0x110 */
} Menu;

typedef struct {
    unsigned short unk_00, pressed, unk_04, repeat;
} Pad;
typedef struct {
    int unk_00[4];
    float width, height;
} Font;
typedef struct {
    float x, y;
    int color;
} Cursor;
typedef struct {
    int unk_000[55];
    int mode;
    int unk_0E0[77];
    int settings_changed;
} System;

extern Menu g_option_menu;
extern Page g_option_pages[];
extern Pad g_system_pad_merged;
extern Font g_text_layout;
extern Cursor g_help_state;
extern System g_system;
extern char g_effect_palettes[];
extern int g_work_ram, g_help_text_enabled;
typedef struct {
    int value;
} Flags;
extern Flags g_system_settings_changed;
extern volatile int g_sound_test_active;
typedef struct {
    int unk_00, max, value;
} Setting;
extern Setting g_option_item_speaker_type;
extern char g_option_title_style[], g_option_string_fmt[], g_option_color_fmt[],
    g_option_font_medium_code[], g_option_font_small_code[], g_option_row_style[];

extern void hud_set_start_prompt(int);
extern void palette_load(void *, int, int, int);
extern int archive_read_file(int, int, int, int, int, int *);
extern void menu_init_checker_background(int, int, int, int);
extern void help_init(void);
extern void camera_reset(void);
extern void fade_start(int kind, int time);
extern void sound_save_console_mode(int);
extern void mode_change(int);
extern void sound_play_se(int kind, int number, int arg, int voice);
extern void bgm_stop(void);
extern int sound_test_update(void);
extern void scroll_draw(void);
extern void text_reset(void);
extern void text_printf(char *format, ...);
extern void text_printf_centered(float x, float y, char *format, ...);
extern void text_set_position(float x, float y);
extern void menu_draw_pulse_panel(float x, float y, float z, float width, float height, int color);
extern void help_draw(void *lines, int text);
extern void menu_draw_green_background(void);

#define ABS(x) ((x) < 0 ? -(x) : (x))

typedef struct MenuItem2 {
    int unk_00[2];
    int value;
} Choice;

typedef struct Prompt {
    int kind; /* 0x00 */
    int unk_04;
    int unk_08;
    int unk_0C[3];
    Choice *choice; /* 0x18 */
} Prompt;

/* One line of the message area, a text per language. */
typedef struct {
    char *text[4];
    int mode, unk_14;
} Line;

typedef struct {
    char *text[4];
} Message;

extern void option_reset_item(int item);
extern int g_system_language; /* language, from 1 */
extern Line g_option_help_lines[];
extern Message g_option_messages[];

typedef struct {
    char unk_00[40];
    int moves;
} Stock;

typedef struct {
    int slot;
    int unk_04[5];
    Stock *item;
} StockLabel;

typedef struct {
    int kind;
    int unk_04[2];
    int unk_0C;
    int page; /* 0x10 */
    int row;
    void (*action)(void); /* 0x18 */
    int value;
} Link;

typedef struct {
    int unk_00[6];
    Link **entries;
} LinkPage; /* 0x1C bytes */

typedef struct {
    int page;
    int row;
    int value;
    int link_value;
    int closing; /* 0x10 */
    int unk_14[16];
    int unk_54;
    int unk_58;
} LinkMenu;

extern char *g_option_mode_labels[];
extern char g_option_mode_list_style[], g_option_mode_list_row_style[];
extern int save_is_extra_mode_unlocked(int number);

typedef struct {
    int slot;
    int unk_04[4];
    int x; /* 0x14 */
    void *item;
    int unk_1C;
    int action; /* 0x20 */
} Caption;

extern int strlen(char *text);
extern char g_option_value_scaled_fmt[], g_option_value_fmt[];
extern void menu_draw_arrows(int priority, float x, float y, float z, float width, float height,
                             float border, int corners, unsigned int color);

extern void option_set_entry_help(Prompt *item);
extern void option_draw_mode_list(StockLabel *label, int position);
extern LinkPage *option_open_page(LinkMenu *menu, register Link *entry);
extern void option_run_link(LinkMenu *menu, Link *entry);
extern int option_get_entry_target(Caption *label);
extern void option_draw_entry_arrows(Caption *label, float y, int priority);
extern void option_draw_entry_value(Caption *label, float x, float y);

/* Open the menu. */
void option_menu_open(void)
{
    register Menu *menu;
    register Font *font;
    register Cursor *cursor;
    register System *system;
    register int text;
    float size;
    unsigned int offset;
    int buffer;

    hud_set_start_prompt(-1);
    palette_load(g_effect_palettes, 416, 608, 0);
    menu = &g_option_menu;
    menu->page = 0;
    menu->row = 0;
    menu->first = 0;
    menu->second = 0;
    menu->closing = 0;
    offset = 0;
    menu->ready = 0;
    buffer = g_work_ram;
    text = archive_read_file(6, 3, offset, buffer, offset, &menu->ready);
    menu->shown = menu->text = text;
    menu->loaded = 0;
    menu->marks[0] = 0;
    menu_init_checker_background(0, 0, 16, 0x80808080);
    font = &g_text_layout;
    size = 1.5f;
    font->width = size;
    font->height = size;
    help_init();
    cursor = &g_help_state;
    cursor->color = 0xA0000000;
    cursor->x = MENU_X;
    camera_reset();
    system = &g_system;
    system->mode = 4;
    system->settings_changed = 0;
    fade_start(SC_FADE_FROM_BLACK, FADE_IN_FRAMES);
}

/* One frame of the menu; -1 when it has closed. */
int option_menu_update(void)
{
    register Menu *menu;
    register Page *page;
    register int step;
    register int chosen;
    int pressed;
    register int repeat;
    register Action action;
    register Entry *entry;
    register Entry **entries;
    register Entry *found;
    register int kind;
    Page *opened;
    register int row;
    register int line;
    register int closing;
    register char *value;
    float top;
    char *format;
    register int start;
    register int mask;
    register Action reset;
    register int turn;
    register int last;
    register float border;
    register float y;
    register float x;
    float scale;

    menu = &g_option_menu;
    step = 0;
    /* Fade-out finished: save the speaker setting and start the game mode. */
    if (menu->closing > FADE_OUT_FRAMES) {
        register Setting *setting = &g_option_item_speaker_type;
        register int number = setting->value;

        sound_save_console_mode(number);
        mode_change(SC_MODE_GAME_START_INIT);
        return -1;
    }
    page = &g_option_pages[menu->page];
    chosen = 0;
    /* Run the page's own update functions. */
    action = menu->first;
    if (action)
        chosen |= action();
    action = menu->second;
    if (action)
        chosen |= action();
    if (!menu->closing) {
        if (page->flags & 16)
            repeat = pressed = 0;
        else {
            register Pad *pad = &g_system_pad_merged;

            pressed = pad->pressed;
            repeat = pad->repeat;
        }
        /* Cancel goes back to the parent page. */
        if (((pressed & SC_PAD_CANCEL) && !(page->flags & 8)) || chosen) {
            opened = (Page *)option_open_page((LinkMenu *)menu, (Link *)page->back);
            pressed = 0;
            if (opened)
                page = opened;
            repeat = 0;
        }
        /* Up and down move the cursor. */
        if (page->count > 1) {
            if (repeat & SC_PAD_DOWN)
                step = 1;
            if (repeat & SC_PAD_UP)
                step = -1;
            if (step)
                sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_1P, 0, SC_SE_VOICE_CURSOR_1P);
        }
        /* Cursor at rest: change the value or open the linked page. */
        if (!step) {
            entry = page->entries[menu->row];
            switch (entry->kind) {
            case ENTRY_LABEL:
                break;
            case ENTRY_VALUE:
                if (repeat & SC_PAD_LEFT)
                    turn = -1;
                else if (repeat & SC_PAD_RIGHT)
                    turn = 1;
                else
                    turn = 0;
                if (turn) {
                    if (entry->item != &g_option_item_speaker_type)
                        g_system_settings_changed.value |= 1;
                    if (option_item_can_step(entry->item, turn)) {
                        option_item_step(entry->item, turn);
                        sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_2P, 0, SC_SE_VOICE_CURSOR_2P);
                    }
                }
                break;
            case ENTRY_PAGE:
                if ((pressed & SC_PAD_DECIDE) && !entry->unk_0C) {
                    opened = (Page *)option_open_page((LinkMenu *)menu, (Link *)entry);
                    if (opened)
                        page = opened;
                }
                break;
            }
        }
        /* Move the cursor to the next row that can be selected. */
        mask = ~8;
        start = 0;
        reset = (Action)bgm_stop;
        row = menu->row;
        last = page->count - 1;
        for (;;) {
            row += step;
            if (row < 0)
                row = last;
            else if (row > last)
                row = start;
            found = page->entries[row];
            kind = found->kind;
            if (kind > 0) {
                if (menu->row != row) {
                    menu->row = row;
                    if (kind == ENTRY_PAGE && found->unk_0C == 1)
                        option_run_link((LinkMenu *)menu, (Link *)found);
                    else {
                        if (menu->second == sound_test_update) {
                            g_sound_test_active = 0;
                            reset();
                            page->flags &= mask;
                        }
                        menu->second = 0;
                    }
                }
                break;
            }
            if (!step)
                step = 1;
        }
    }
    /* Draw the title and the rows. */
    if (!(page->flags & 32)) {
        scroll_draw();
        text_reset();
        text_printf(g_option_title_style, 1, 0.8f, 10, 2);
        if (menu->page == 5)
            top = 112.0f;
        else
            top = 48.0f;
        text_printf_centered(SC_SCREEN_CENTER_X, top, g_option_string_fmt, page->title);
        text_printf(g_option_color_fmt, 7);
        x = page->y;
        y = page->x;
        entries = page->entries;
        if (page->flags & 4) {
            border = 24.0f;
            text_printf(g_option_font_medium_code);
        } else {
            border = 16.0f;
            text_printf(g_option_font_small_code);
        }
        border = (x - border) / 2.0f;
        format = g_option_row_style;
        line = menu->row;
        while (*entries) {
            if (!line) {
                if (menu->page != 5)
                    option_set_entry_help((Prompt *)*entries);
                if (menu->page == 1)
                    option_draw_mode_list((StockLabel *)*entries, menu->row);
                scale = 1.1f;
                text_printf(format, CHOSEN_ROW_ALPHA, CHOSEN_ROW_COLOR, scale);
                if (page->count != 1)
                    menu_draw_pulse_panel(30.0f, y - border, MENU_DEPTH, 580.0f, x, PANEL_COLOR);
                option_draw_entry_arrows((Caption *)*entries, y, repeat);
            } else {
                if ((*entries)->kind < 0) {
                    scale = 1.0f;
                    text_printf(format, ROW_ALPHA, OFF_ROW_COLOR, scale);
                } else {
                    scale = 1.0f;
                    text_printf(format, ROW_ALPHA, SC_COLOR_LIGHT_GREY, scale);
                }
            }
            value = (char *)option_get_entry_target((Caption *)*entries);
            if (value) {
                if (page->flags & 1)
                    text_printf_centered(SC_SCREEN_CENTER_X, y, g_option_string_fmt, value);
                else {
                    text_set_position(50.0f, y);
                    text_printf(g_option_string_fmt, value);
                }
            }
            option_draw_entry_value((Caption *)*entries++, y, scale);
            y += x;
            line--;
            if (0) /* SHC regalloc barrier */
                format++;
        }
        if (g_help_text_enabled)
            help_draw(g_option_help_lines, menu->shown);
        menu_draw_green_background();
    }
    closing = menu->closing;
    if (closing)
        menu->closing = closing + 1;
    return 0;
}

int option_reset_game_options(void)
{
    int i;

    for (i = 0; i <= 11; i++)
        option_reset_item(i);
    g_system_settings_changed.value = 1;
    return 0;
}

/* Put up the texts of an entry: its own, and the one for its current choice below. */
void option_set_entry_help(Prompt *item)
{
    register int language = g_system_language - 1;
    int message = item->unk_08;
    char *text;
    Line *lines;

    if (message != -1) {
        if (ABS(item->kind) == 1) {
            Prompt *list = item;
            Choice *choice = list->choice;

            message += choice->value;
            text = g_option_messages[message].text[language];
        } else
            text = 0;
    } else
        text = 0;
    lines = g_option_help_lines;
    lines[1].text[language] = text;
    message = item->unk_04;
    if (message != -1)
        text = g_option_messages[message].text[language];
    else
        text = 0;
    if (text)
        lines[0].text[language] = text;
}

void option_set_help_line(int line, int message, int mode)
{
    Line *out = &g_option_help_lines[line];
    int language;
    language = g_system_language;
    language--;
    out->text[language] = g_option_messages[message].text[language];
    out->mode = mode;
}

void option_set_help(int message, int mode)
{
    Line *lines = g_option_help_lines;
    register int language;

    lines->mode = mode;
    language = g_system_language - 1;
    lines[0].text[language] = g_option_messages[message].text[language];
    lines[1].text[language] = 0;
}

/* List of the moves an item stands for. */
void option_draw_mode_list(StockLabel *label, int position)
{
    int slot = label->slot;
    register float x;
    register float y;
    float left;
    register int short_list;
    register int i;
    float limit;
    register Stock *item;
    register int moves;

    if ((slot < 0 ? -slot : slot) == 1) {
        item = label->item;
        moves = item->moves;
        x = 368.0f;
        limit = 268.0f;
        left = limit;
        if (position < 6)
            y = left;
        else
            y = 90.0f;
        menu_draw_pulse_panel(left, y + -8.0f, MENU_DEPTH, 200.0f, 120.0f, OUTLINE_COLOR);
        text_printf(g_option_mode_list_style, 0.8f, 7);
        short_list = save_is_extra_mode_unlocked(SC_RULE_EXTRA_SURVIVAL);
        for (i = 0; i < MODE_ROWS; i++) {
            if (moves & 1)
                text_printf(g_option_mode_list_row_style, CHOSEN_ROW_ALPHA, SC_COLOR_LIGHT_GREY);
            else
                text_printf(g_option_mode_list_row_style, ROW_ALPHA, OFF_ROW_COLOR);
            text_printf_centered(x, y, g_option_string_fmt, g_option_mode_labels[i]);
            moves >>= 1;
            if (!short_list) {
                y += MODE_ROW_HEIGHT;
                if (i == 4) {
                    i++;
                    moves >>= 1;
                }
            } else {
                y += 12.0f;
            }
        }
    }
}

/* Open the page an entry leads to. */
LinkPage *option_open_page(LinkMenu *menu, register Link *entry)
{
    register int number;
    register void (*action)(void);
    LinkPage *page;
    int kind;
    float *width;
    Link *from = entry;

    number = from->page;
    if (number < 0) {
        if (menu->closing == 0) {
            menu->closing = 1;
            fade_start(SC_FADE_TO_BLACK, FADE_OUT_FRAMES);
            sound_play_se(SC_SE_BANK_MENU, SC_SE_CANCEL, 0, 0);
        }
        page = 0;
    } else {
        page = &((LinkPage *)g_option_pages)[number];
        menu->unk_58 = menu->unk_54;
        action = from->action;
        if (action)
            action();
        if (menu->page != number) {
            width = &g_help_state.x;
            if (number == 5)
                *width = 331.0f;
            else
                *width = MENU_X;
            menu->row = from->row;
            menu->value = from->value;
            if (menu->page < number)
                sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_1P, 0, SC_SE_VOICE_CURSOR_1P);
            else
                sound_play_se(SC_SE_BANK_MENU, SC_SE_CANCEL, 0, 0);
            menu->page = number;
            from = page->entries[menu->row];
            kind = from->kind;
            if (kind == ENTRY_PAGE && from->unk_0C == 1)
                option_run_link(menu, from);
            else
                menu->link_value = 0;
        } else {
            menu->link_value = from->value;
            sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, SC_SE_VOICE_DECIDE_1P);
        }
    }
    return page;
}

void option_run_link(LinkMenu *menu, Link *entry)
{
    register void (*action)(void);

    if (entry->page == menu->page) {
        action = entry->action;
        if (action)
            action();
        menu->link_value = entry->value;
    }
}

/* What choosing a label leads to. */
int option_get_entry_target(Caption *label)
{
    int zero = 0;
    int target;
    Caption *other;

    switch (ABS(label->slot)) {
    case ENTRY_LABEL:
        goto none;
    case ENTRY_VALUE:
        other = label;
        target = *(int *)other->item;
        break;
    case ENTRY_PAGE:
        other = label;
        target = other->action;
        break;
    default:
    none:
        target = zero;
        break;
    }
    return target;
}

/* Frame around an item, with the corners it has free. */
void option_draw_entry_arrows(Caption *label, float y, int priority)
{
    MenuItem *item;
    register char *text;
    float width;
    float first;
    register float last;
    Caption *other;
    unsigned int corners;
    unsigned int up;
    register float border;
    int pri;

    switch (ABS(label->slot)) {
    default:
        break;
    case ENTRY_VALUE:
        other = label;
        item = other->item;
        text = option_item_get_text(item);
        width = strlen(text) * LETTER_WIDTH + 4.0f;
        if (*text == '{')
            width = width * 2.0f;
        if (!(item->flags & 0x20000000)) {
            first = (float)item->value;
            last = (float)item->max;
            first -= 1.0f;
            up = first < 0.0f || first > last ? 0 : 1;
            first += 2.0f;
            corners = first < 0.0f || first > last ? 0 : 1;
            corners |= up << 1;
            corners = corners << 2;
        } else
            corners = 12;
        pri = priority;
        border = 8.0f;
        menu_draw_arrows(pri, (float)other->x, y + border, ARROW_DEPTH, width, 10.0f, border,
                         corners, ARROW_COLOR);
        break;
    }
}

void option_draw_text_arrows(float x, float y, char *text, int corners, int priority)
{
    register float width = strlen(text) * LETTER_WIDTH * 1.1f + 4.0f;
    float border = 8.0f;
    float left;
    float size = width;
    register unsigned int color = ARROW_COLOR;

    left = x;
    left = width / 2.0f + left;
    menu_draw_arrows(priority, left, border + y, ARROW_DEPTH, size, 10.0f, border, corners, color);
}

void option_draw_entry_value(Caption *label, float x, float y)
{
    MenuItem *item;
    Caption *other;
    char *text;
    register int color;

    switch (ABS(label->slot)) {
    default:
        break;
    case ENTRY_VALUE:
        other = label;
        item = other->item;
        if (option_item_is_default(item))
            color = 0xFF20E020;
        else
            color = SC_COLOR_LIGHT_GREY;
        text = option_item_get_text(item);
        if (*text == '{')
            text_printf_centered((float)other->x - y * 11.0f, x, g_option_value_scaled_fmt, color,
                                 y * 1.6f, y * 1.2f, text);
        else
            text_printf_centered((float)other->x, x, g_option_value_fmt, color, text);
        break;
    }
}
