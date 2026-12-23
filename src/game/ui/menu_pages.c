/* @unit 8c0329a0-8c032cc0 -round=zero -speed */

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
    Object *o = menu_window_get(self);
    int n = 0;

    switch (g_battle_mode_work.shown) {
    case 1:
    case 2:
        n = 0;
        break;
    case 4:
    case 5:
        n = 1;
        break;
    case 7:
    case 8:
        n = 2;
        break;
    case 9:
        n = 3;
        break;
    case 12:
    case 13:
    case 14:
        n = 4;
        break;
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
        n = 5;
        break;
    case 20:
        n = 6;
        break;
    }
    o->cursor = n;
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
    Object *o = menu_window_get(self);

    g_battle_mode_work.page = page;
    g_battle_mode_work.item = first + o->cursor;
    close_page(self, 1);
}

/* Marks the chosen row and, a second later, closes the page (or its parent). */
static void close_page(Object *self, int stay)
{
    if (g_battle_mode_work.closing) {
        Object *o = menu_window_get(self);
        Table *table = o->table;
        Row *row = &table->row[o->cursor];

        o->flags |= 4;
        g_battle_mode_work.timer++;
        if (g_battle_mode_work.timer > 60) {
            row->active = 1;
            menu_window_close(stay ? o->parent : self);
        }
    }
}

void practice_dummy_menu_confirm(void)
{
    if (g_battle_mode_work.closing == 0) {
        g_battle_mode_work.shown = g_battle_mode_work.item;
        g_battle_mode_work.closing = 1;
        g_battle_mode_work.timer = 0;
        sound_play_se(3, 37, 0, 5);
    }
}

void practice_dummy_menu_stand_open(Object *self)
{
    Object *o = menu_window_get(self);

    o->cursor = practice_dummy_menu_find_cursor(1, 3);
}

void practice_dummy_menu_stand_update(Object *self)
{
    practice_dummy_menu_update_page(self, 3, 1);
}

void practice_dummy_menu_crouch_open(Object *self)
{
    Object *o = menu_window_get(self);

    o->cursor = practice_dummy_menu_find_cursor(4, 6);
}

void practice_dummy_menu_crouch_update(Object *self)
{
    practice_dummy_menu_update_page(self, 4, 4);
}

void practice_dummy_menu_down_open(Object *self)
{
    Object *o = menu_window_get(self);

    o->cursor = practice_dummy_menu_find_cursor(7, 8);
}

void practice_dummy_menu_down_update(Object *self)
{
    practice_dummy_menu_update_page(self, 5, 7);
}

void practice_dummy_menu_jump_open(Object *self)
{
    Object *o = menu_window_get(self);

    o->cursor = practice_dummy_menu_find_cursor(9, 11);
}

void practice_dummy_menu_jump_update(Object *self)
{
    practice_dummy_menu_update_page(self, 6, 9);
}

void practice_dummy_menu_run_open(Object *self)
{
    Object *o = menu_window_get(self);

    o->cursor = practice_dummy_menu_find_cursor(12, 14);
}

void practice_dummy_menu_run_update(Object *self)
{
    practice_dummy_menu_update_page(self, 7, 12);
}

void practice_dummy_menu_attack_open(Object *self)
{
    Object *o = menu_window_get(self);

    o->cursor = practice_dummy_menu_find_cursor(15, 19);
}

void practice_dummy_menu_attack_update(Object *self)
{
    practice_dummy_menu_update_page(self, 8, 15);
}

void practice_dummy_menu_impact_open(Object *self)
{
    Object *o = menu_window_get(self);

    o->cursor = practice_dummy_menu_find_cursor(20, 21);
}

void practice_dummy_menu_impact_update(Object *self)
{
    practice_dummy_menu_update_page(self, 9, 20);
}
