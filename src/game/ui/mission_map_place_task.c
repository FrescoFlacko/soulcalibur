/* @unit 8c0576c0-8c057dc0 -round=zero -speed */
/* Mission mode: one place on the map; also the "save" item of the menu. */
#include "game/sc_ui_defs.h"

#define LETTER_WIDTH 12
#define WINDOW_MARGIN 16
#define WINDOW_HEIGHT 34.0f
#define WINDOW_COLOR 0xff004000
#define WINDOW_DEPTH 400.0f
#define SCREEN_LEFT 8.0f /* windows stay inside these */
#define SCREEN_RIGHT 632.0f
#define SCREEN_BOTTOM 416.0f
#define WINDOW_BELOW 42 /* below the place, or above it if there is no room */
#define WINDOW_ABOVE 58
#define PULSE_ANGLE 0xf0000 /* the mark pulses 15 times in 360 frames */
#define PULSE_FRAMES 360
#define PULSE_SIZE 48.0f
#define NEW_MARK_PULSE_MIN 136
#define PLACE_PULSE_MIN 159
#define SHADOW_COLOR 0xc0000000
#define NEW_MARK_SHADE 0x60000000
#define ICON_SIZE 32.0f

typedef struct {
    short id;
    short unk_02;
    short x, y;
    char pad_08[0x18];
    char name[1][32];
} Entry;
typedef struct {
    short unk_00;
    short page;
    short x, y, z;
} Spot;
typedef struct {
    int unk_00;
    short count;
    char pad_06[0x2A];
    Spot *spot[1];
} Tab;
typedef struct {
    int state;
    int timer;
    char pad_08[0x20];
    Tab *tab;
    float scroll;
    char pad_30[4];
    int page;
    int hovered_place;
    int chosen_place;
    int unk_40;
    int next;
    int unk_48;
    float x, y;
} Menu;
typedef struct {
    int title;
    int count;
    int items;
    float x, y, w, h;
    int opened;
    int draw;
    char pad_24[4];
    unsigned color;
    char pad_2C[4];
    int flags;
    int hidden;
} Window;
typedef struct {
    int state;
    int unk_04;
} Result;
typedef struct {
    Entry *entry;
    Window window;
    Result res;
    int handle;
    int unk_48;
    int id;
    short unk_50;
    short dim;
    short is_new;
    short hidden;
} Marker;
typedef struct {
    char pad_00[0x20];
    float x, y, z;
    char pad_2C[0x14];
    Marker marker;
} Task;
typedef struct {
    char pad_00[0xEC];
    int lang;
    char pad_F0[0x24];
    int tick;
} System;
typedef struct {
    char pad_000[0x398];
    short x, y, z;
} Flags;
typedef struct {
    short page;
    short x, y, z;
} Place;
typedef struct {
    float x, y, w, h, z;
} Box;
extern Menu g_mode_work;
extern Task *g_task_current;
extern Flags g_mission_save;
extern System g_system;
extern char k_fmt_mission_window_label[], k_fmt_mission_new_mark[],
    k_fmt_mission_new_mark_measure[];
extern void sound_play_se(int, int, int, int);
extern int strlen(char *);
extern int mission_is_place_open(Flags *f, int id);
typedef void Draw(float x, float y, float z, float w, float h, int no, int pal, int flip,
                  unsigned color, int mode);
extern volatile Draw mission_draw_icon;
extern int menu_window_open(Window *, int, int, int);
extern void menu_window_close();
extern Result menu_window_update(int, float);
extern void text_printf(char *fmt, ...);
extern float math_sin_angle16(int);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern float text_measure(char *fmt, ...);
extern void render_gradient_box(Box *box, unsigned *colors, int mode, int flags);
#define MENU g_mode_work
#define FLAGS g_mission_save
#define SYS g_system
void mission_menu_select_save(void)
{
    menu_window_close();
    MENU.state = SC_MISSION_STATE_SAVE;
    sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, SC_SE_VOICE_DECIDE_1P);
}

/* One place on the mission map: opens the window with its name while the cursor is within its radius, tells the
 * map that it is under the cursor, and draws its icon.
 *
 * The icon pulses while the place is under the cursor, is green while the place has a mission that was not
 * cleared, and has a NEW mark if it has one that was never played. */
void mission_map_place_task(void)
{
    Task *task = g_task_current;
    Marker *marker = &task->marker;
    float dx, dy, dist_sq, radius_sq;
    float x;
    int cell;
    float w;
    float z;
    unsigned pulse;
    unsigned color;
    switch (MENU.state) {
    case SC_MISSION_STATE_GOTO_SELECT:
    case SC_MISSION_STATE_GOTO_GALLERY:
        goto update;
    case SC_MISSION_STATE_SELECT:
    case SC_MISSION_STATE_SCROLL_MAP:
    case SC_MISSION_STATE_START_BATTLE:
        if (marker->handle >= 0) {
            switch (marker->res.state) {
            case SC_WINDOW_ACTIVE:
            case SC_WINDOW_OPENING:
                menu_window_close(marker->handle);
                break;
            default:
                break;
            }
        }
        goto update;
    case SC_MISSION_STATE_SAVE:
        if (marker->handle >= 0) {
            switch (marker->res.state) {
            case SC_WINDOW_ACTIVE:
            case SC_WINDOW_OPENING:
                menu_window_close(marker->handle);
                break;
            default:
                break;
            }
        }
        break;
    }
    /* Is the cursor on this place? */
    dx = MENU.x + MENU.scroll - task->x;
    if (0)
        task++; /* SHC regalloc barrier */
    dy = MENU.y - task->y;
    dist_sq = dx * dx + dy * dy;
    radius_sq = task->z;
    radius_sq = radius_sq * radius_sq;
    if (marker->handle < 0 && MENU.state != SC_MISSION_STATE_SAVE) {
        if (0)
            radius_sq++; /* SHC regalloc barrier */
        if (mission_is_place_open(&FLAGS, marker->id) && dist_sq <= radius_sq) {
            /* Open the name window below the place, or above it near the bottom of the screen. */
            int length = strlen(marker->entry->name[SYS.lang - 1]);
            marker->window.title = 0;
            marker->window.count = 0;
            marker->window.items = 0;
            marker->window.w = (length + 2) * LETTER_WIDTH + WINDOW_MARGIN;
            marker->window.h = WINDOW_HEIGHT;
            marker->window.x = marker->entry->x - marker->window.w / 2.0f + -8.0f;
            marker->window.y = marker->entry->y + WINDOW_BELOW;
            marker->window.opened = 0;
            marker->window.draw = 0;
            marker->window.color = WINDOW_COLOR;
            marker->window.hidden = 0;
            marker->window.flags = 0;
            if (marker->window.x < SCREEN_LEFT)
                marker->window.x = SCREEN_LEFT;
            else if (marker->window.x + marker->window.w > SCREEN_RIGHT)
                marker->window.x = SCREEN_RIGHT - marker->window.w;
            if (marker->window.y + marker->window.h > SCREEN_BOTTOM)
                marker->window.y = marker->entry->y - WINDOW_ABOVE;
            if (marker->hidden)
                marker->window.y = 512.0f;
            marker->handle = menu_window_open(&marker->window, 0, -2, 0);
        }
    } else {
        switch (marker->res.state) {
        case SC_WINDOW_ACTIVE:
        case SC_WINDOW_OPENING:
            if (dist_sq > radius_sq)
                menu_window_close(marker->handle);
            break;
        default:
            break;
        }
    }
update:
    if (marker->handle >= 0) {
        /* Run the window and report the place. */
        marker->res = menu_window_update(marker->handle, WINDOW_DEPTH);
        if (marker->res.state == SC_WINDOW_FREE)
            marker->handle = -1;
    }
    if (marker->handle >= 0) {
        if (marker->res.state == SC_WINDOW_ACTIVE) {
            text_printf(k_fmt_mission_window_label, marker->window.x + 18.0f,
                        marker->window.y + 8.0f, 500.0f, SC_COLOR_WHITE,
                        marker->entry->name[SYS.lang - 1]);
            MENU.hovered_place = marker->id;
            MENU.chosen_place = marker->id;
        } else if (marker->res.state == SC_WINDOW_OPENING || MENU.state == SC_MISSION_STATE_SAVE) {
            MENU.hovered_place = marker->id;
            MENU.chosen_place = marker->id;
        }
    } else if ((MENU.state == SC_MISSION_STATE_SAVE || MENU.state == SC_MISSION_STATE_POPUP_WAIT) &&
               radius_sq > dist_sq) {
        MENU.hovered_place = marker->id;
        MENU.chosen_place = marker->id;
    }
    if (!mission_is_place_open(&FLAGS, marker->id))
        return;
    if (marker->hidden)
        return;
    /* The icon and its shadow. */
    x = task->x - MENU.scroll;
    if (!(x < 0.0f) && !(x > SC_SCREEN_WIDTH_F)) {
        cell = 164;
        z = 200.0f;
        if (MENU.hovered_place != marker->id) {
            if (marker->dim)
                color = 0xff3ae83a;
            else
                color = SC_COLOR_WHITE;
            mission_draw_icon(x + -2.0f, task->y + -3.0f, z, ICON_SIZE, ICON_SIZE, cell, 35, 0,
                              color, SC_ICON_ALPHA);
            mission_draw_icon(x, task->y, 190.0f, ICON_SIZE, ICON_SIZE, cell, 35, 0, SHADOW_COLOR,
                              SC_ICON_ALPHA);
        } else {
            pulse =
                math_sin_angle16(SYS.tick * PULSE_ANGLE / PULSE_FRAMES) * PULSE_SIZE + PULSE_SIZE;
            pulse += PLACE_PULSE_MIN;
            if (marker->dim)
                color = (pulse >> 2) << 16 | pulse << 8 | pulse >> 2;
            else
                color = pulse << 16 | pulse << 8 | pulse;
            color |= SC_COLOR_OPAQUE;
            mission_draw_icon(x, task->y, z, ICON_SIZE, ICON_SIZE, cell, 35, 0, color,
                              SC_ICON_ALPHA);
        }
        if (marker->is_new) {
            /* The NEW mark on a dark band. */
            Box box;
            unsigned colors[4];
            pulse =
                math_sin_angle16(SYS.tick * PULSE_ANGLE / PULSE_FRAMES) * PULSE_SIZE + PULSE_SIZE;
            color = SHADOW_COLOR;
            pulse = pulse + NEW_MARK_PULSE_MIN;
            color |= pulse << 8;
            text_printf_centered(x, task->y + -32.0f, k_fmt_mission_new_mark, z, color);
            w = text_measure(k_fmt_mission_new_mark_measure, z, color);
            box.x = x - w / 2.0f;
            box.y = task->y + -33.0f;
            box.w = w;
            box.h = 8.0f;
            box.z = 190.0f;
            colors[0] = colors[1] = NEW_MARK_SHADE;
            colors[2] = colors[3] = SC_COLOR_BLACK;
            render_gradient_box(&box, colors, SC_LIST_TRANSLUCENT, SC_BLEND_ALPHA);
            box.x = x - w / 2.0f;
            box.y = task->y + -25.0f;
            box.w = w;
            box.h = 8.0f;
            box.z = 190.0f;
            colors[0] = colors[1] = SC_COLOR_BLACK;
            colors[2] = colors[3] = NEW_MARK_SHADE;
            render_gradient_box(&box, colors, SC_LIST_TRANSLUCENT, SC_BLEND_ALPHA);
        }
    }
}
