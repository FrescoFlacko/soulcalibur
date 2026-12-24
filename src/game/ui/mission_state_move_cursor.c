/* @unit 8c05aaa0-8c05af60 -round=zero -speed */
/* Mission mode: moves the cursor over the map; also the ways out to other screens. */
#include "game/sc_ui_defs.h"

typedef struct {
    short id;
    short page;
    short x, y;
    char pad_08[3];
    signed char hidden;
} Entry;
typedef struct {
    int unk_00;
    short count;
    char pad_06[0x2A];
    Entry *entry[1];
} Tab;
typedef struct {
    unsigned short held, trig;
    char pad_04[8];
    signed char x, y;
} Pad;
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
typedef struct {
    char pad_000000[0x52A53C];
    int turned_by_arrow;
} Net;
typedef struct {
    char pad_0000[0x240];
    int load_done;
    char pad_0244[0x3C];
    int load_request;
} System;
typedef struct {
    char b[0x40];
} Flags;
typedef struct {
    char pad_00[16];
    int enabled;
} Mode;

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

/* The player moves the cursor over the mission map. A, X or Start opens the popup menu, or turns the page if the
 * cursor is on an arrow; the shoulder buttons turn the page too, if it has an open place. The stick moves the
 * cursor in any direction, the directions by five pixels. With nothing held the cursor glides to the place it is
 * on. */
void mission_state_move_cursor(void)
{
    int unused1;
    int unused0;
    Pad *pad = g_match_pads[0];
    int trig = pad->trig;
    int held;
    int i;
    int other_page;
    int found;
    Tab *tab;
    Entry *place;
    float x;
    float y;
    float dx;
    float dy;
    float dist;
    int near_place;
    Entry *unused_entry;
    if (trig & (SC_PAD_DECIDE | SC_PAD_START)) {
        if ((g_mode_work.hovered_arrow != 0) && (!(trig & SC_PAD_START))) {
            g_mode_work.state = SC_MISSION_STATE_SCROLL_MAP;
            g_mode_work.page_step = g_mode_work.hovered_arrow;
            g_work_ram->turned_by_arrow = 1;
            sound_play_se(SC_SE_BANK_MENU, SC_SE_WINDOW_OPEN, 0, SC_SE_VOICE_ANY);
            return;
        } else if (g_mode_work.hovered_place >= 0) {
            g_mission_popup_mission_row.enabled = 1;
            g_mode_work.popup_cursor = 1;
        } else {
            g_mission_popup_mission_row.enabled = 0;
            g_mode_work.popup_cursor = 0;
        }
        g_mode_work.state = SC_MISSION_STATE_POPUP_MENU;
        return;
    } else
        tab = g_mode_work.tab;
    /* Turn the page: only towards one with an open place. */
    if ((trig & SC_PAD_PAGE_LEFT) && ((g_mode_work.page - 1) >= 0)) {
        other_page = g_mode_work.page - 1;
        found = 0;
        for (i = 0; i < tab->count; i += 1) {
            place = *(tab->entry + i);
            if (place->page != other_page)
                continue;
            if (place->hidden != 0)
                continue;
            if (mission_is_place_open(&g_mission_save, place->id)) {
                found = 1;
                break;
            }
        }
        if (found) {
            g_mode_work.state = SC_MISSION_STATE_SCROLL_MAP;
            g_mode_work.page_step = -1;
            g_work_ram->turned_by_arrow = 0;
            sound_play_se(SC_SE_BANK_MENU, SC_SE_WINDOW_OPEN, 0, SC_SE_VOICE_ANY);
        }
    } else if ((trig & SC_PAD_PAGE_RIGHT) && ((g_mode_work.page + 1) < 3)) {
        other_page = g_mode_work.page + 1;
        found = 0;
        for (i = 0; i < tab->count; i++) {
            place = tab->entry[i];
            if (place->page != other_page)
                continue;
            if (place->hidden != 0)
                continue;
            if (mission_is_place_open(&g_mission_save, place->id)) {
                found = 1;
                found = found;
                break;
            }
        }
        if (found) {
            g_mode_work.state = SC_MISSION_STATE_SCROLL_MAP;
            g_mode_work.page_step = 1;
            g_work_ram->turned_by_arrow = 0;
            sound_play_se(SC_SE_BANK_MENU, SC_SE_WINDOW_OPEN, 0, SC_SE_VOICE_ANY);
        }
    }
    /* Move the cursor. */
    held = pad->held;
    x = g_mode_work.x;
    y = g_mode_work.y;
    if ((_builtin_fabsf(pad->x) < 40.0f) && (_builtin_fabsf(pad->y) < 40.0f)) {
        if (!(held & SC_PAD_DIRECTIONS)) {
            near_place = g_mode_work.cursor;
            if (near_place >= 0) {
                place = g_mode_work.tab->entry[near_place];
                dx = place->x - x;
                dy = place->y - y;
                if ((dist = (dx * dx) + (dy * dy)) <= 25.0f) {
                    x = place->x;
                    y = place->y;
                } else {
                    dist = _builtin_sqrtf(dist);
                    dx *= 5.0f;
                    x += dx / dist;
                    dy *= 5.0f;
                    y += dy / dist;
                }
            }
        } else {
            if (held & SC_PAD_UP)
                y -= 5.0f;
            else if (SC_PAD_DOWN & held)
                y += 5.0f;
            if (held & SC_PAD_RIGHT)
                x += 5.0f;
            else if (held & SC_PAD_LEFT)
                x -= 5.0f;
        }
    } else {
        x += pad->x / 15.0f;
        y = y + (pad->y / 15.0f);
    }
    /* Keep it on the screen. */
    if (y < 32.0f)
        y = 32.0f;
    else if (y > 424.0f)
        y = 424.0f;
    if (x < 8.0f)
        x = 8.0f;
    else if (x > 608.0f)
        x = 608.0f;
    g_mode_work.x = x;
    g_mode_work.y = y;
}

void mission_state_goto_gallery(void)
{
    int time = g_mode_work.timer;

    if (time == 0) {
        fade_start(SC_FADE_TO_BLACK, 48);
        bgm_fade_out(0x100);
    } else if (time == 16) {
        bgm_stop();
        g_system.load_done = 0;
        g_system.load_request = archive_read_file(
            8, 0, 0, ((int)g_work_ram + SC_ALIGN_32) & ~SC_ALIGN_32, 0, &g_system.load_done);
    } else if (time > 48)
        mode_change(SC_MODE_GALLERY_INIT);
}

void mission_state_goto_character_select(void)
{
    int time = g_mode_work.timer;

    if (time == 0) {
        fade_start(SC_FADE_TO_BLACK, 48);
        bgm_fade_out(0x100);
    } else if (time == 16) {
        bgm_stop();
        select_load_data_start(g_work_ram);
    } else if (time > 48)
        mode_change(SC_MODE_CHARACTER_SELECT_INIT);
}
