/* @unit 8c0575c0-8c0576c0 -round=zero -speed */
typedef struct { char pad_00[10]; signed char count; short id[1]; } Entry;
typedef struct { char pad_00[0x30]; Entry *entry[1]; } Tab;
typedef struct { char pad_000000[0x52a534]; int sel; int shown; } Net;
typedef struct { char pad_000[0x208]; short flag[1]; } Flags;
typedef struct { int state; char pad_04[0x24]; Tab *table; char pad_2C[12]; int index; } Menu;
extern Menu g_mode_work;
extern Net *g_work_ram;
extern Flags g_mission_save;
typedef int Check(Flags *, int);
extern volatile Check mission_is_unlocked;
extern void menu_window_close(void);
extern void sound_play_se(int, int, int, int);

void mission_menu_select_mission(void)
{
    Entry *e;
    int sel;
    int i;

    menu_window_close();
    g_mode_work.state = 5;
    g_work_ram->shown = -1;
    e = g_mode_work.table->entry[g_mode_work.index];
    sel = 0;
    for (i = 0; i < e->count; i++) {
        if (!mission_is_unlocked(&g_mission_save, e->id[i]))
            break;
        sel = i;
        if (!g_mission_save.flag[e->id[i]])
            break;
    }
    g_work_ram->sel = sel;
    sound_play_se(3, 47, 0, -1);
}

void mission_menu_select_quit(void)
{
    menu_window_close();
    g_mode_work.state = 8;
    sound_play_se(3, 49, 0, -1);
}
