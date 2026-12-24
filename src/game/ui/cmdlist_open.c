/* @unit 8c0a1ba0-8c0a1da0 -round=zero -speed */
/* Move list: opens the page of a player's character. */
#include "game/sc_ui_defs.h"

typedef struct {
    void *data;
    short unk_04;
    short kind;
    int unk_08;
} Item;
typedef struct {
    short top;
    unsigned char page, tab;
    short unk_04, count, text, unk_0A, slide;
    char unk_0E, scroll;
    short marks[5];
    char tops[6];
} Row; /* 0x20 bytes */
typedef struct {
    char unk_0000[0x5C30];
    int character;
    char unk_5C34[0x5CC4 - 0x5C34];
    int move_family;
    char unk_5CC8[0x787A - 0x5CC8];
    short gamepad_pressed;
    char unk_787C[0x86DC - 0x787C];
} Player;
typedef struct {
    short unk_00, pressed;
    int unk_04[3];
} Pad;
typedef struct {
    Pad pad[19];
    int player;
    int unk_134;
    int pause_allowed;
} Input;
typedef struct {
    char unk_000[100];
    int mode;
    char unk_068[0x394 - 0x68];
    int forced_counter_type;
} GameWork;
typedef struct {
    char unk_00[52];
    int unk_34;
} Body;
typedef struct {
    char unk_00[12];
    Body *body;
    int unk_10;
    int child;
    char unk_18[8];
    int unk_20;
} Node;

extern int g_system_pause_view;
extern int g_cmdlist_tab_flags[5];
extern Row g_cmdlist_rows[2];
extern Item **g_cmdlist_move_tables[];
extern short g_cmdlist_open_unused_flag, g_cmdlist_help_page_flip, g_cmdlist_tab_index,
    g_cmdlist_tab_step;
extern int g_cmdlist_demo_state, g_cmdlist_blink_timer, g_cmdlist_saved_counter_type,
    g_cmdlist_saved_ai_difficulty, g_cmdlist_tab_arrow_timer, g_battle_mode_work;
extern Input g_system;
extern Player g_fighters[2];
extern GameWork g_match[];
extern void sound_play_announcer(int song);
extern Node *menu_window_get(int id);

int cmdlist_is_demo_playing(void)
{
    return g_system_pause_view == SC_PAUSE_VIEW_RUNNING;
}

void cmdlist_clear_tab_marks(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        g_cmdlist_rows[0].marks[i] = 0;
        g_cmdlist_rows[1].marks[i] = 0;
        g_cmdlist_tab_flags[i] = 0;
    }
}

/* Number of items of a kind; items without a kind always count. */
int cmdlist_count_moves(Item *item, int kind)
{
    int count = 0;

    while (item->data) {
        unsigned short own = item->kind;

        if (!own || own == kind)
            count++;
        item++;
    }
    return count;
}

void cmdlist_open(int id)
{
    Player *player;
    Row *row;
    Node *node;
    Node *child;
    int number, i;

    cmdlist_clear_tab_marks();
    g_cmdlist_blink_timer = 0;
    g_cmdlist_tab_index = 0;
    g_cmdlist_tab_step = 0;
    g_cmdlist_tab_arrow_timer = 0;
    g_cmdlist_saved_counter_type = g_match[0].forced_counter_type;
    if (g_match[0].mode == 6)
        g_cmdlist_saved_ai_difficulty = g_battle_mode_work;
    number = g_system.player;
    player = &g_fighters[number];
    row = &g_cmdlist_rows[number];
    row->text = -1;
    row->scroll = 0;
    row->slide = 0;
    sound_play_announcer(31 + player->character);
    g_cmdlist_open_unused_flag = 0;
    g_cmdlist_demo_state = 0;
    g_cmdlist_help_page_flip = 0;
    if (row->page != player->move_family) {
        row->page = player->move_family;
        row->top = 0;
        row->tab = 0;
        for (i = 0; i < 6; i++)
            row->tops[i] = 0;
    }
    row->count = cmdlist_count_moves(g_cmdlist_move_tables[row->page][row->tab], player->character);
    node = menu_window_get(id);
    child = menu_window_get(node->child);
    g_system.pause_allowed = 0;
    node->unk_20 = 1;
    child->body->unk_34 = 1;
    g_system.pad[0].pressed = 0;
    g_system.pad[1].pressed = 0;
    g_system.pad[2].pressed = 0;
    g_system.pad[3].pressed = 0;
    g_fighters[0].gamepad_pressed = 0;
    g_fighters[1].gamepad_pressed = 0;
}
