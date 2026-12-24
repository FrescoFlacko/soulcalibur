/* @unit 8c0329a0-8c032cc0 -round=zero -speed */
#include "game/sc_ui_defs.h"

#define DUMMY_STAND 1 /* what the practice dummy does: the first number of each page */
#define DUMMY_CROUCH 4
#define DUMMY_DOWN 7
#define DUMMY_JUMP 9
#define DUMMY_RUN 12
#define DUMMY_ATTACK 15
#define DUMMY_IMPACT 20

/* The pages of a menu: each has a routine that marks its current row and one that opens it. */

typedef struct Row Row;
typedef struct Table Table;
typedef struct Object Object;

struct Row {
    int unk_00;
    int unk_04;
    int unk_08;
    int unk_0C;
    int active;
    int unk_14;
};

struct Table {
    int unk_00;
    int unk_04;
    Row *row;
};

struct Object {
    int unk_00;
    int unk_04;
    int cursor;
    Table *table;
    int unk_10;
    Object *parent;
    int unk_18;
    int unk_1C;
    int flags;
};

typedef struct {
    int unk_00;
    int shown;
    int item;
    int unk_0C;
    int unk_10;
    int unk_14;
    int unk_18;
    int page;
    int closing;
    int timer;
} Select;

extern Select g_battle_mode_work;
extern int g_profile_page_index, g_practice_menu_state;
extern Object *menu_window_get(Object *self);
extern void menu_window_close(Object *self);
extern void sound_play_se(int a, int b, int c, int d);

void practice_dummy_menu_root_open(Object *self)
{
    Object *window = menu_window_get(self);
    int cursor = 0;

    switch (g_battle_mode_work.shown) {
    case DUMMY_STAND:
    case DUMMY_STAND + 1:
        cursor = 0;
        break;
    case DUMMY_CROUCH:
    case DUMMY_CROUCH + 1:
        cursor = 1;
        break;
    case DUMMY_DOWN:
    case DUMMY_DOWN + 1:
        cursor = 2;
        break;
    case DUMMY_JUMP:
        cursor = 3;
        break;
    case DUMMY_RUN:
    case DUMMY_RUN + 1:
    case DUMMY_RUN + 2:
        cursor = 4;
        break;
    case DUMMY_ATTACK:
    case DUMMY_ATTACK + 1:
    case DUMMY_ATTACK + 2:
    case DUMMY_ATTACK + 3:
    case DUMMY_ATTACK + 4:
        cursor = 5;
        break;
    case DUMMY_IMPACT:
        cursor = 6;
        break;
    }
    window->cursor = cursor;
}

static void close_page(Object *self, int stay);

void practice_dummy_menu_root_update(Object *self)
{
    menu_window_get(self);
    g_profile_page_index = -1;
    if (0) /* SHC regalloc barrier */
        menu_window_get(self);
    g_practice_menu_state = 2;
}

int practice_dummy_menu_find_cursor(int first, int last)
{
    if (g_battle_mode_work.shown >= first && g_battle_mode_work.shown <= last)
        last = g_battle_mode_work.shown - first;
    else
        last = 0;
    return last;
}

void practice_dummy_menu_update_page(Object *self, int page, int first)
{
    Object *window = menu_window_get(self);

    g_battle_mode_work.page = page;
    g_battle_mode_work.item = first + window->cursor;
    close_page(self, 1);
}

/* Marks the chosen row and, a second later, closes the page (or its parent). */
static void close_page(Object *self, int stay)
{
    if (g_battle_mode_work.closing) {
        Object *window = menu_window_get(self);
        Table *table = window->table;
        Row *row = &table->row[window->cursor];

        window->flags |= 4;
        g_battle_mode_work.timer++;
        if (g_battle_mode_work.timer > 60) {
            row->active = 1;
            menu_window_close(stay ? window->parent : self);
        }
    }
}

void practice_dummy_menu_confirm(void)
{
    if (g_battle_mode_work.closing == 0) {
        g_battle_mode_work.shown = g_battle_mode_work.item;
        g_battle_mode_work.closing = 1;
        g_battle_mode_work.timer = 0;
        sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, SC_SE_VOICE_DECIDE_1P);
    }
}

void practice_dummy_menu_stand_open(Object *self)
{
    Object *window = menu_window_get(self);

    window->cursor = practice_dummy_menu_find_cursor(DUMMY_STAND, DUMMY_STAND + 2);
}

void practice_dummy_menu_stand_update(Object *self)
{
    practice_dummy_menu_update_page(self, 3, DUMMY_STAND);
}

void practice_dummy_menu_crouch_open(Object *self)
{
    Object *window = menu_window_get(self);

    window->cursor = practice_dummy_menu_find_cursor(DUMMY_CROUCH, DUMMY_CROUCH + 2);
}

void practice_dummy_menu_crouch_update(Object *self)
{
    practice_dummy_menu_update_page(self, 4, DUMMY_CROUCH);
}

void practice_dummy_menu_down_open(Object *self)
{
    Object *window = menu_window_get(self);

    window->cursor = practice_dummy_menu_find_cursor(DUMMY_DOWN, DUMMY_DOWN + 1);
}

void practice_dummy_menu_down_update(Object *self)
{
    practice_dummy_menu_update_page(self, 5, DUMMY_DOWN);
}

void practice_dummy_menu_jump_open(Object *self)
{
    Object *window = menu_window_get(self);

    window->cursor = practice_dummy_menu_find_cursor(DUMMY_JUMP, DUMMY_JUMP + 2);
}

void practice_dummy_menu_jump_update(Object *self)
{
    practice_dummy_menu_update_page(self, 6, DUMMY_JUMP);
}

void practice_dummy_menu_run_open(Object *self)
{
    Object *window = menu_window_get(self);

    window->cursor = practice_dummy_menu_find_cursor(DUMMY_RUN, DUMMY_RUN + 2);
}

void practice_dummy_menu_run_update(Object *self)
{
    practice_dummy_menu_update_page(self, 7, DUMMY_RUN);
}

void practice_dummy_menu_attack_open(Object *self)
{
    Object *window = menu_window_get(self);

    window->cursor = practice_dummy_menu_find_cursor(DUMMY_ATTACK, DUMMY_ATTACK + 4);
}

void practice_dummy_menu_attack_update(Object *self)
{
    practice_dummy_menu_update_page(self, 8, DUMMY_ATTACK);
}

void practice_dummy_menu_impact_open(Object *self)
{
    Object *window = menu_window_get(self);

    window->cursor = practice_dummy_menu_find_cursor(DUMMY_IMPACT, DUMMY_IMPACT + 1);
}

void practice_dummy_menu_impact_update(Object *self)
{
    practice_dummy_menu_update_page(self, 9, DUMMY_IMPACT);
}
