/* @unit 8c0575c0-8c0576c0 -round=zero -speed */
/* Mission mode: the menu items that open the mission list or leave. */
#include "game/sc_ui_defs.h"

typedef struct {
    char pad_00[10];
    signed char count;
    short id[1];
} Entry;
typedef struct {
    char pad_00[0x30];
    Entry *entry[1];
} Tab;
typedef struct {
    char pad_000000[0x52a534];
    int sel;
    int shown;
} Net;
typedef struct {
    char pad_000[0x208];
    short flag[1];
} Flags;
typedef struct {
    int state;
    char pad_04[0x24];
    Tab *table;
    char pad_2C[12];
    int index;
} Menu;
extern Menu g_mode_work;
extern Net *g_work_ram;
extern Flags g_mission_save;
typedef int Check(Flags *, int);
extern volatile Check mission_is_unlocked;
extern void menu_window_close(void);
extern void sound_play_se(int, int, int, int);

void mission_menu_select_mission(void)
{
    Entry *entry;
    int sel;
    int i;

    menu_window_close();
    g_mode_work.state = SC_MISSION_STATE_SELECT;
    g_work_ram->shown = -1;
    entry = g_mode_work.table->entry[g_mode_work.index];
    sel = 0;
    for (i = 0; i < entry->count; i++) {
        if (!mission_is_unlocked(&g_mission_save, entry->id[i]))
            break;
        sel = i;
        if (!g_mission_save.flag[entry->id[i]])
            break;
    }
    g_work_ram->sel = sel;
    sound_play_se(SC_SE_BANK_MENU, SC_SE_WINDOW_OPEN, 0, SC_SE_VOICE_ANY);
}

void mission_menu_select_quit(void)
{
    menu_window_close();
    g_mode_work.state = SC_MISSION_STATE_QUIT_TO_TITLE;
    sound_play_se(SC_SE_BANK_MENU, SC_SE_CANCEL, 0, SC_SE_VOICE_ANY);
}
