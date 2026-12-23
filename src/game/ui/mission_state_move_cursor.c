/* @unit 8c05aaa0-8c05af60 -round=zero -speed */
typedef struct {
    short id;
    short page;
    short x, y;
    char pad_08[3];
    signed char hidden;
} Entry;
typedef struct { int unk_00; short count; char pad_06[0x2A]; Entry *entry[1]; } Tab;
typedef struct { unsigned short held, trig; char pad_04[8]; signed char x, y; } Pad;
typedef struct {
    int state;
    int timer;
    char pad_08[0x20];
    Tab *tab;
    char pad_2C[8];
    int page;
    int hovered_place;
    int cursor;
    int hovered_arrow;
    int page_step;
    int popup_cursor;
    float x, y;
} Menu;
typedef struct { char pad_000000[0x52A53C]; int turned_by_arrow; } Net;
typedef struct { char pad_0000[0x240]; int load_done; char pad_0244[0x3C]; int load_request; } System;
typedef struct { char b[0x40]; } Flags;
typedef struct { char pad_00[16]; int enabled; } Mode;

extern Menu g_mode_work;
extern Pad *g_match_pads[2];

extern Net *g_work_ram;
extern Flags g_mission_save;
extern Mode g_mission_popup_mission_row;
extern System g_system;
#define fabsf(x) _builtin_fabsf(x)
#define sqrtf(x) _builtin_sqrtf(x)
extern int mission_is_place_open(Flags *f, int id);
extern void sound_play_se(int, int, int, int);
extern void fade_start(int, int);
extern void bgm_fade_out(int);
extern void bgm_stop(void);
extern int archive_read_file(int, int, int, int, int, int *);
extern void mode_change(int);
extern void select_load_data_start(Net *);

void mission_state_move_cursor(void) {
    int v1;
    int v0;
    Pad *pad = g_match_pads[0];
    int trig = pad->trig;
    int held;
    int i;
    int n;
    int found;
    Tab *tab;
    Entry *e;
    float x;
    float y;
    float dx;
    float dy;
    float d;
    int k;
    Entry *f;
    if (trig & 0x8240) {
        if ((g_mode_work.hovered_arrow != 0) && (!(trig & 0x8000))) {
            g_mode_work.state = 6;
            g_mode_work.page_step = g_mode_work.hovered_arrow;
            g_work_ram->turned_by_arrow = 1;
            sound_play_se(3, 47, 0, -1);
            return;
        }
        else if (g_mode_work.hovered_place >= 0) {
            g_mission_popup_mission_row.enabled = 1;
            g_mode_work.popup_cursor = 1;
        }
        else
        {
            g_mission_popup_mission_row.enabled = 0;
            g_mode_work.popup_cursor = 0;
        }
        g_mode_work.state = 1;
        return;
    }
    else tab = g_mode_work.tab;
    if ((trig & 20) && ((g_mode_work.page - 1) >= 0)) {
        n = g_mode_work.page - 1;
        found = 0;
        for (i = 0; i < tab->count; i += 1) {
            e = *(tab->entry + i);
            if (e->page != n)
                continue;
            if (e->hidden != 0)
                continue;
            if (mission_is_place_open(&g_mission_save, e->id)) {
                found = 1;
                break;
            }
        }
        if (found) {
            g_mode_work.state = 6;
            g_mode_work.page_step = -1;
            g_work_ram->turned_by_arrow = 0;
            sound_play_se(3, 47, 0, -1);
        }
    }
    else
        if ((trig & 0x88) && ((g_mode_work.page + 1) < 3)) {
        n = g_mode_work.page + 1;
        found = 0;
        for (i = 0; i < tab->count; i++) {
            e = tab->entry[i];
            if (e->page != n)
                continue;
            if (e->hidden != 0)
                continue;
            if (mission_is_place_open(&g_mission_save, e->id)) {
                found = 1;
                found = found;
                break;
            }
        }
        if (found) {
            g_mode_work.state = 6;
            g_mode_work.page_step = 1;
            g_work_ram->turned_by_arrow = 0;
            sound_play_se(3, 47, 0, -1);
        }
    }
    held = pad->held;
    x = g_mode_work.x;
    y = g_mode_work.y;
    if ((_builtin_fabsf(pad->x) < 40.0f) && (_builtin_fabsf(pad->y) < 40.0f)) {
        if (!(held & 0x3C00)) {
            k = g_mode_work.cursor;
            if (k >= 0) {
                e = g_mode_work.tab->entry[k];
                dx = e->x - x;
                dy = e->y - y;
                if ((d = (dx * dx) + (dy * dy)) <= 25.0f) {
                    x = e->x;
                    y = e->y;
                }
                else
                {
                    d = _builtin_sqrtf(d);
                    dx *= 5.0f;
                    x += dx / d;
                    dy *= 5.0f;
                    y += dy / d;
                }
            }
        }
        else
        {
            if (held & 0x2000)
                y -= 5.0f;
            else
                if (0x1000 & held)
                y += 5.0f;
            if (held & 0x400)
                x += 5.0f;
            else
                if (held & 0x800)
                x -= 5.0f;
        }
    }
    else
    {
        x += pad->x / 15.0f;
        y = y + (pad->y / 15.0f);
    }
    if (y < 32.0f)
        y = 32.0f;
    else
        if (y > 424.0f)
        y = 424.0f;
    if (x < 8.0f)
        x = 8.0f;
    else
        if (x > 608.0f)
        x = 608.0f;
    g_mode_work.x = x;
    g_mode_work.y = y;
}

void mission_state_goto_gallery(void)
{
    int t = g_mode_work.timer;

    if (t == 0) {
        fade_start(6, 48);
        bgm_fade_out(0x100);
    } else if (t == 16) {
        bgm_stop();
        g_system.load_done = 0;
        g_system.load_request = archive_read_file(8, 0, 0, ((int)g_work_ram + 31) & ~31, 0, &g_system.load_done);
    } else if (t > 48)
        mode_change(60);
}

void mission_state_goto_character_select(void)
{
    int t = g_mode_work.timer;

    if (t == 0) {
        fade_start(6, 48);
        bgm_fade_out(0x100);
    } else if (t == 16) {
        bgm_stop();
        select_load_data_start(g_work_ram);
    } else if (t > 48)
        mode_change(14);
}
