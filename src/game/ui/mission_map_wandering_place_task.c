/* @unit 8c057dc0-8c058900 -round=zero -speed */
/* Mission mode: the place on the map that moves around. */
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
    int selected_id;
    int hovered_id;
    int unk_40;
    int next;
    int unk_48;
    float x, y;
} Menu;
typedef struct {
    int title;
    int item_count;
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
    int unk_50;
    short is_new;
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
extern Place k_wandering_place_positions[];
extern char k_fmt_mission_window_label[], k_fmt_mission_new_mark[],
    k_fmt_mission_new_mark_measure[];
extern int rand(void);
extern int strlen(char *);
extern int mission_is_place_open(Flags *f, int id);
typedef void Draw(float x, float y, float z, float w, float h, int no, int pal, int flip,
                  unsigned color, int mode);
extern volatile Draw mission_draw_icon;
extern int menu_window_open(Window *, int, int, int);
extern void menu_window_close(int);
extern Result menu_window_update(int, float);
extern void text_printf(char *fmt, ...);
extern float math_sin_angle16(int);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern float text_measure(char *fmt, ...);
extern void render_gradient_box(Box *box, unsigned *colors, int mode, int flags);

#define MENU g_mode_work
#define FLAGS g_mission_save
#define SYS g_system

/* The place on the mission map that moves. Each time the map scrolls it takes a random position from the table for
 * the new page; the new position is stored in the save data and in the page list once the player is back on the
 * map. Otherwise it works like mission_map_place_task(), with an animated icon. */
void mission_map_wandering_place_task(void)
{
    Task *task = g_task_current;
    Marker *marker = &task->marker;
    float dx, dy, dist_sq, radius_sq;
    float task_y;
    int handle;
    float x;
    int y;
    int cell;
    float w;
    unsigned pulse;
    unsigned color;

    switch (MENU.state) {
    case SC_MISSION_STATE_GOTO_SELECT:
    case SC_MISSION_STATE_GOTO_GALLERY:
        goto update;
    case SC_MISSION_STATE_SCROLL_MAP:
        if (MENU.timer == 0) {
            /* The map starts to scroll: pick one of the positions on the new page. */
            int k = MENU.page + MENU.next;
            int choices = 0;
            int i;
            for (i = 0; k_wandering_place_positions[i].page >= 0; i++)
                if (k == k_wandering_place_positions[i].page)
                    choices++;
            choices = rand() % choices;
            for (i = 0; i < k_wandering_place_positions[i].page >= 0; i = i + 1)
                if (k == k_wandering_place_positions[i].page) {
                    choices = choices - 1;
                    if (choices < 0)
                        break;
                }
            task->x = k * SC_SCREEN_WIDTH + k_wandering_place_positions[i].x;
            task->y = k_wandering_place_positions[i].y;
            task->z = k_wandering_place_positions[i].z;
        }
    case SC_MISSION_STATE_SELECT:
    case SC_MISSION_STATE_START_BATTLE:
        if (marker->handle >= 0) {
            switch (marker->res.state) {
            case SC_WINDOW_ACTIVE:
            case SC_WINDOW_OPENING:
                handle = marker->handle;
                menu_window_close(handle);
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
    case SC_MISSION_STATE_MOVE_CURSOR:
    case SC_MISSION_STATE_POPUP_MENU:
    case SC_MISSION_STATE_POPUP_WAIT:
        if ((int)task->x != FLAGS.x || (int)task->y != FLAGS.y) {
            /* Keep the new position. */
            Tab *tab = MENU.tab;
            FLAGS.x = task->x;
            FLAGS.y = task->y;
            FLAGS.z = task->z;
            tab->spot[tab->count - 1]->page = (int)task->x / SC_SCREEN_WIDTH;
            tab->spot[tab->count - 1]->x = (int)task->x % SC_SCREEN_WIDTH;
            tab->spot[tab->count - 1]->y = task->y;
            tab->spot[tab->count - 1]->z = task->z;
        }
        break;
    }
    /* Is the cursor on this place? */
    dx = MENU.x + MENU.scroll - task->x;
    task_y = task->y;
    dy = MENU.y - task_y;
    dist_sq = dx * dx + dy * dy;
    radius_sq = task->z;
    radius_sq = radius_sq * radius_sq;
    if (marker->handle < 0 && MENU.state != SC_MISSION_STATE_SAVE &&
        MENU.state != SC_MISSION_STATE_POPUP_WAIT) {
        if (mission_is_place_open(&FLAGS, marker->id) && dist_sq <= radius_sq) {
            int choices = strlen(marker->entry->name[SYS.lang - 1]);
            marker->window.title = 0;
            marker->window.item_count = 0;
            marker->window.items = 0;
            marker->window.w = (choices + 2) * LETTER_WIDTH + WINDOW_MARGIN;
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
    if (marker->handle < 0)
        goto idle;
    /* Run the window and report the place. */
    marker->res = menu_window_update(marker->handle, WINDOW_DEPTH);
    if (marker->res.state == SC_WINDOW_FREE)
        marker->handle = -1;
    if (marker->handle >= 0) {
        if (marker->res.state == SC_WINDOW_ACTIVE) {
            text_printf(k_fmt_mission_window_label, marker->window.x + 18.0f,
                        marker->window.y + 8.0f, 500.0f, SC_COLOR_WHITE,
                        marker->entry->name[SYS.lang - 1]);
            MENU.selected_id = marker->id;
            MENU.hovered_id = marker->id;
        } else if (marker->res.state == SC_WINDOW_OPENING || MENU.state == SC_MISSION_STATE_SAVE) {
            MENU.selected_id = marker->id;
            MENU.hovered_id = marker->id;
        }
    } else
    idle:
        if ((MENU.state == SC_MISSION_STATE_SAVE || MENU.state == SC_MISSION_STATE_POPUP_WAIT) &&
            radius_sq > dist_sq) {
            MENU.selected_id = marker->id;
            MENU.hovered_id = marker->id;
        }
    if (!mission_is_place_open(&FLAGS, marker->id))
        return;
    cell = (SYS.tick >> 1 & 15) + 170;
    y = task->y + -16.0f;
    /* The icon with its ground picture and shadow. */
    x = task->x - MENU.scroll;
    if (!(x < 0.0f) && !(x > SC_SCREEN_WIDTH_F)) {
        if (MENU.selected_id != marker->id) {
            mission_draw_icon(x + -2.0f, y - 3, 200.0f, 64.0f, 64.0f, cell, 38, 0, SC_COLOR_WHITE,
                              SC_ICON_ADD);
            mission_draw_icon(x + -2.0f, y + 13, 190.0f, ICON_SIZE, ICON_SIZE, 169, 37, 0,
                              SC_COLOR_WHITE, SC_ICON_ALPHA);
            mission_draw_icon(x, y + 16, 180.0f, ICON_SIZE, ICON_SIZE, 169, 37, 0, SHADOW_COLOR,
                              SC_ICON_ALPHA);
        } else {
            pulse =
                math_sin_angle16(SYS.tick * PULSE_ANGLE / PULSE_FRAMES) * PULSE_SIZE + PULSE_SIZE;
            pulse += PLACE_PULSE_MIN;
            color = SC_COLOR_OPAQUE | (pulse << 16 | pulse << 8 | pulse);
            mission_draw_icon(x, y, 200.0f, 64.0f, 64.0f, cell, 38, 0, color, SC_ICON_ADD);
            mission_draw_icon(x, y + 16, 190.0f, ICON_SIZE, ICON_SIZE, 169, 37, 0, color,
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
            text_printf_centered(x, y - 16, k_fmt_mission_new_mark, 200.0f, color);
            w = text_measure(k_fmt_mission_new_mark_measure, 200.0f, color);
            box.x = x - w / 2.0f;
            box.y = y - 17;
            box.w = w;
            box.h = 8.0f;
            box.z = 190.0f;
            colors[0] = colors[1] = NEW_MARK_SHADE;
            colors[2] = colors[3] = SC_COLOR_BLACK;
            render_gradient_box(&box, colors, SC_LIST_TRANSLUCENT, SC_BLEND_ALPHA);
            box.x = x - w / 2.0f;
            box.y = y - 9;
            box.w = w;
            box.h = 8.0f;
            box.z = 190.0f;
            colors[0] = colors[1] = SC_COLOR_BLACK;
            colors[2] = colors[3] = NEW_MARK_SHADE;
            render_gradient_box(&box, colors, SC_LIST_TRANSLUCENT, SC_BLEND_ALPHA);
        }
    }
    /* While the map scrolls, also draw it where it was. */
    if (MENU.state == SC_MISSION_STATE_SCROLL_MAP) {
        x = FLAGS.x - MENU.scroll;
        y = FLAGS.y;
        y = y - 16;
        if (!(x < 0.0f) && !(x > SC_SCREEN_WIDTH_F)) {
            mission_draw_icon(x + -2.0f, y - 3, 200.0f, 64.0f, 64.0f, cell, 38, 0, SC_COLOR_WHITE,
                              SC_ICON_ADD);
            mission_draw_icon(x + -2.0f, y + 13, 190.0f, ICON_SIZE, ICON_SIZE, 169, 37, 0,
                              SC_COLOR_WHITE, SC_ICON_ALPHA);
            mission_draw_icon(x, y + 16, 180.0f, ICON_SIZE, ICON_SIZE, 169, 37, 0, SHADOW_COLOR,
                              SC_ICON_ALPHA);
        }
        if (marker->is_new) {
            Box box;
            unsigned colors[4];
            pulse =
                math_sin_angle16(SYS.tick * PULSE_ANGLE / PULSE_FRAMES) * PULSE_SIZE + PULSE_SIZE;
            color = SHADOW_COLOR;
            pulse += NEW_MARK_PULSE_MIN;
            color = color | pulse << 8;
            text_printf_centered(x, y - 16, k_fmt_mission_new_mark, 200.0f, color);
            w = text_measure(k_fmt_mission_new_mark_measure, 200.0f, color);
            box.x = x - w / 2.0f;
            box.y = y - 17;
            box.w = w;
            box.h = 8.0f;
            box.z = 190.0f;
            colors[0] = colors[1] = NEW_MARK_SHADE;
            colors[2] = colors[3] = SC_COLOR_BLACK;
            render_gradient_box(&box, colors, SC_LIST_TRANSLUCENT, SC_BLEND_ALPHA);
            box.x = x - w / 2.0f;
            box.y = y - 9;
            box.w = w;
            box.h = 8.0f;
            box.z = 190.0f;
            colors[0] = colors[1] = SC_COLOR_BLACK;
            colors[2] = colors[3] = NEW_MARK_SHADE;
            render_gradient_box(&box, colors, SC_LIST_TRANSLUCENT, SC_BLEND_ALPHA);
        }
    }
}
