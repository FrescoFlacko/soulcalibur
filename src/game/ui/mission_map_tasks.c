/* @unit 8c058900-8c059720 @fill NOP -round=zero -speed */
/* Mission mode: the parts of the map screen, such as arrows, points, pictures and the window of
   a place. */
#include "game/sc_ui_defs.h"

#define MISSION_WORK 0x262000 /* the mission mode's part of the work memory */
#define DIALOG_FONT 4
#define SCREEN_LEFT 8.0f /* windows stay inside these */
#define SCREEN_RIGHT 632.0f
#define PICTURE_COUNT 30
#define SHADOW_FRAMES 16
#define DARKEN_FRAMES 16
#define DARKEN_ALPHA 176
#define SAVER_WAIT_FRAMES 18000 /* five minutes */
#define SAVER_LEVEL_MAX 64
#define SAVER_ALPHA 160

typedef struct {
    short held;
} Pad;
typedef struct {
    int v, sel;
} Status;
typedef struct {
    int unk_00;
    int menu[3];
    float x, y, w, h;
    int opened, draw, centered;
    unsigned color;
    int unk_30, flags, hidden;
    Status st;
    int id;
    char unk_48[8];
    short sel;
} Window;
typedef struct {
    char unk_00[32];
    float x, y;
    char unk_28[16];
    int counter, payload;
} Task;
typedef struct {
    int unk_00;
    float scale;
} MenuSlot;
typedef struct {
    int error;
    int w, h;
    char unk_0C[8];
    int cols, rows;
    int col, row, step, done, total;
    char *pixels;
    char **slot;
} Image;
typedef struct {
    short id, slot;
    char unk_04[7];
    char hidden;
} Place;
typedef struct {
    char unk_00[4];
    short count;
    char unk_06[42];
    Place *places[1];
} Map;
typedef struct {
    int mode;
    char unk_04[28];
    char *buf;
    char unk_24[4];
    Map *map;
    char unk_2C[8];
    int page;
    char unk_38[8];
    int hovered_arrow;
    char unk_44[8];
    float x, y;
} State;
typedef struct {
    char unk_00[96];
    unsigned char pad_kind[140];
    int lang;
    char unk_F0[36];
    int tick;
} Sys;
typedef struct {
    char unk_00[36];
    int ids[3];
} Files;
typedef struct {
    char unk_00[12];
    int restart;
    char unk_10[17980];
    int slots[1];
} Cache;
typedef struct {
    int id;
    char unk_04[20];
    float x;
    char unk_1C[4];
    float w;
} Panel;
typedef struct {
    float x0, y0, x1, y1, z;
} Quad;

extern Task *g_task_current;
extern State g_mode_work;
extern Sys g_system;
typedef struct {
    char a[68];
    Panel p;
} Dlg;
extern char *g_work_ram;
extern Files *g_mission_book;
extern Pad *g_match_pads[];
extern int g_stage_preview_data[];
extern int g_mission_save[];
extern int g_main_player_side;
extern char k_fmt_map_page_button_r[], k_fmt_map_page_button_z[], k_fmt_map_page_button_l[],
    k_fmt_map_page_button_c[], k_fmt_mission_window_label[];
extern char k_fmt_mission_difficulty_stars[], k_fmt_mission_win_ratio[];
extern char *g_mission_next_map_texts[], *g_mission_difficulty_texts[],
    *g_mission_win_ratio_texts[], *g_mission_select_destination_texts[];
extern void task_destroy(Task *, int);
extern void menu_window_close(int);
extern MenuSlot *menu_window_get(int);
extern int menu_window_open(int *menu, int, int, Pad *);
extern Status menu_window_update(int id, float z);
extern int mission_is_place_open(int *, int);
extern int input_get_player_port(int);
extern void mission_draw_icon(float x, float y, float z, float w, float ht, int no, int pal,
                              int flip, unsigned color, int mode);
extern void mission_draw_stage_picture(float x, float y, float z, float scale);
extern void menu_draw_bevel_box(float x, float y, float w, float h, float z, unsigned color);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern float text_measure(char *fmt, ...);
extern void text_printf(char *fmt, ...);
extern void text_set_font(int), text_set_color(unsigned), text_set_depth(float),
    text_set_proportional(int);
extern void jpeg_open(int, int, Image *);
extern void jpeg_decode_next_macroblock(char *);
extern void render_fill_box(Quad *, unsigned, int);

typedef struct {
    char unk_00[68];
} MapWindowSlot;
typedef struct {
    char unk_00[0x52a010];
    MapWindowSlot slot[4];
} World;

/* The arrow at the left or right edge of the mission map. It is there while the next page on that side has an open
 * place. While the cursor is on it a window says that it leads to the next map. */
void mission_map_page_arrow_task(void)
{
    Task *task = g_task_current;
    Window *window = (Window *)(task + 1);
    State *state = &g_mode_work;
    Sys *sys;
    int found, sel, i, held, mode;
    Map *map;
    Place *place;
    float x, sway, inside, cursor_dx, cursor_dy, center_y, half, depth;
    unsigned color;

    mode = state->mode;
    if (state->mode == SC_MISSION_STATE_GOTO_SELECT || mode == SC_MISSION_STATE_GOTO_GALLERY) {
        if (window->id < 0) {
            task_destroy(task, SC_TASK_END);
            return;
        }
    close:
        switch (window->st.v) {
        case SC_WINDOW_ACTIVE:
        case SC_WINDOW_OPENING:
            menu_window_close(window->id);
        }
        window->st = menu_window_update(window->id, 400.0f);
        if (window->st.v == SC_WINDOW_FREE)
            window->id = -1;
        return;
    }
    if (mode == SC_MISSION_STATE_SELECT)
        return;
    found = 0;
    sel = window->sel + state->page;
    map = state->map;
    if (sel < 0 || sel >= 3)
        goto close;
    /* Look for an open place on that page. */
    for (i = 0; i < map->count; i++) {
        place = map->places[i];
        if (place->slot != sel)
            continue;
        if (place->hidden || !mission_is_place_open(g_mission_save, place->id))
            continue;
        else {
            found = 1;
            break;
        }
    }
    if (!found)
        goto close;
    /* The arrow, swaying, with the name of the button that does the same. */
    center_y = 240.0f;
    x = (float)(window->sel < 0 ? 8 : 568);
    color = SC_COLOR_WHITE;
    sys = &g_system;
    half = 32.0f;
    depth = 200.0f;
    sway = (float)(sys->tick >> 2 & 7);
    if (window->sel > 0)
        mission_draw_icon(x + sway + half, center_y, depth, 64.0f, half, 160, 32, 1, color,
                          SC_ICON_ALPHA);
    else
        mission_draw_icon(x - sway + half, center_y, depth, 64.0f, half, 160, 32, 0, color,
                          SC_ICON_ALPHA);
    if (state->mode == SC_MISSION_STATE_MOVE_CURSOR) {
        held = sys->pad_kind[input_get_player_port(g_main_player_side)] & 128;
        if (window->sel > 0) {
            if (!held)
                text_printf_centered(x + half, 264.0f, k_fmt_map_page_button_r, depth);
            else
                text_printf_centered(x + half, 264.0f, k_fmt_map_page_button_z, depth);
        } else {
            if (!held)
                text_printf_centered(x + half, 264.0f, k_fmt_map_page_button_l, depth);
            else
                text_printf_centered(x + half, 264.0f, k_fmt_map_page_button_c, depth);
        }
    }
    /* Open or close the window as the cursor enters or leaves. */
    cursor_dx = state->x - x;
    cursor_dy = state->y - center_y;
    inside =
        (float)(cursor_dy > -16.0f && cursor_dy < 16.0f && cursor_dx >= 0.0f && cursor_dx < 64.0f);
    if (window->id < 0) {
        if (inside) {
            window->menu[0] = 0;
            window->menu[1] = 0;
            window->menu[2] = 0;
            window->w = 220.0f;
            window->h = 34.0f;
            window->x = x - window->w / 2.0f + -8.0f;
            window->y = 292.0f;
            window->opened = 0;
            window->draw = 0;
            window->color = 0xff000080;
            window->hidden = 0;
            window->flags = 0;
            if (window->x < SCREEN_LEFT)
                window->x = SCREEN_LEFT;
            else if (window->x + window->w > SCREEN_RIGHT)
                window->x = SCREEN_RIGHT - window->w;
            window->id = menu_window_open(window->menu, 0, -2, 0);
            state->hovered_arrow = window->sel;
        }
    } else {
        switch (window->st.v) {
        case SC_WINDOW_ACTIVE:
        case SC_WINDOW_OPENING:
            if (inside == 0.0f)
                menu_window_close(window->id);
            else
                state->hovered_arrow = window->sel;
        }
    }
    if (window->id >= 0) {
        window->st = menu_window_update(window->id, 400.0f);
        if (window->st.v == SC_WINDOW_FREE)
            window->id = -1;
        if (window->id >= 0 && window->st.v == SC_WINDOW_ACTIVE)
            text_printf(k_fmt_mission_window_label, window->x + 18.0f, window->y + 8.0f, 500.0f,
                        color, g_mission_next_map_texts[sys->lang - 1]);
    }
}

void mission_stage_picture_task(void)
{
    Task *task = g_task_current;
    Panel *panel = (Panel *)&((World *)g_work_ram)->slot[1];
    if (g_mode_work.mode != 5)
        if (panel->id < 0) {
            task_destroy(task, SC_TASK_END);
            return;
        }
    if (panel->id >= 0) {
        MenuSlot *slot = menu_window_get(panel->id);
        mission_draw_stage_picture(panel->x + panel->w / 2.0f, 88.0f, 400.0f, slot->scale);
    }
}

void mission_points_display_task(void)
{
    Task *task = g_task_current;
    Panel *panel = (Panel *)&((World *)g_work_ram)->slot[1];
    MenuSlot *slot;
    float x, y, width, height, center_x, center_y, unused_y;

    if (g_mode_work.mode != 5)
        if (panel->id < 0) {
            task_destroy(task, SC_TASK_END);
            return;
        }
    if (panel->id < 0)
        return;
    slot = menu_window_get(panel->id);
    if ((unsigned short)task->payload == 0) {
        height = 61.0f;
        width = 136.0f;
    } else {
        height = 98.0f;
        width = 156.0f;
    }
    x = panel->x + (panel->w + 256.0f) / 2.0f + 8.0f;
    y = -(height / 2.0f) + 88.0f;
    center_x = x + width / 2.0f;
    center_y = height / 2.0f + y;
    width *= slot->scale;
    height *= slot->scale;
    x = center_x - width / 2.0f;
    y = center_y - height / 2.0f;
    menu_draw_bevel_box(x, y, width, height, 800.0f, 0xd0003020);
    if (slot->scale < 1.0f)
        return;
    text_set_depth(900.0f);
    text_set_color(SC_COLOR_WHITE);
    text_set_font(DIALOG_FONT);
    text_printf_centered(x + width / 2.0f, y + 8.0f, g_mission_difficulty_texts[g_system.lang - 1]);
    y += 21.0f;
    {
        char buffer[8];
        int i;
        for (i = 0; i < (unsigned)task->counter; i++)
            buffer[i] = '*';
        buffer[i] = 0;
        text_printf_centered((float)(int)(x + width / 2.0f), y + 12.0f,
                             k_fmt_mission_difficulty_stars, SC_COLOR_YELLOW, buffer);
    }
    text_set_color(SC_COLOR_WHITE);
    y += 30.0f;
    if ((unsigned short)task->payload) {
        text_set_font(DIALOG_FONT);
        text_printf_centered(x + width / 2.0f, y, g_mission_win_ratio_texts[g_system.lang - 1]);
        y += 15.0f;
        {
            unsigned packed_ratio;
            text_printf_centered((float)(int)x + width / 2.0f, y + 8.0f, k_fmt_mission_win_ratio,
                                 900.0f, SC_COLOR_YELLOW, (unsigned short)(packed_ratio >> 16),
                                 (unsigned short)(packed_ratio = task->payload));
        }
    }
}

typedef struct {
    char unk_00[0x2c8000];
    char buf[0x300000];
} Heap;

/* Decodes the pictures of the mission map in the background, 20 JPEG macroblocks per frame: the three map pictures
 * first, then the 27 stage previews. A picture that is already there is skipped. The task ends when none is left,
 * or when the player leaves the map. */
void mission_picture_decode_task(void)
{
    Task *task = g_task_current;
    int index = g_task_current->counter;
    Files *files = g_mission_book;
    Image *job = (Image *)(task + 1);
    int *tab;
    int next;

    if (g_mode_work.mode == SC_MISSION_STATE_GOTO_SELECT ||
        g_mode_work.mode == SC_MISSION_STATE_GOTO_GALLERY) {
        task_destroy(task, SC_TASK_END);
        return;
    }
    tab = g_stage_preview_data;
    if (((Cache *)(((Heap *)g_work_ram)->buf + MISSION_WORK))->restart != 0 && task->payload != 0) {
        if (index < 3)
            index = files->ids[index];
        else
            index = tab[index - 3];
        jpeg_open(index, 0x80000, job);
        goto init;
    }
    /* Nothing in progress: find the next missing picture and open it. */
    if (task->payload == 0) {
        int id;
        char **slot;
        do {
            Files *book;
            next = task->counter = task->counter + 1;
            book = files;
            if (next >= PICTURE_COUNT) {
                task_destroy(task, SC_TASK_END);
                return;
            }
            if (next < 3) {
                slot = &((char **)(((Heap *)g_work_ram)->buf + MISSION_WORK))[next];
                id = book->ids[next];
            } else {
                slot = (char **)((Cache *)(((Heap *)g_work_ram)->buf + MISSION_WORK))->slots +
                       (next - 3);
                id = tab[next - 3];
            }
        } while (*slot != 0);
        jpeg_open(id, 0x80000, job);
        if (job->error != 0) {
            /* Not a JPEG file: use the data as it is. */
            *slot = (char *)id;
            goto end;
        }
        job->pixels = g_mode_work.buf;
        g_mode_work.buf = ((job->w * job->h * 2 + SC_ALIGN_32) & ~SC_ALIGN_32) + g_mode_work.buf;
        job->slot = slot;
    init:
        job->done = job->row = job->col = 0;
        job->step = job->w / 2;
        job->total = job->cols * job->rows;
        task->payload = 1;
    end:
        ((Cache *)(((Heap *)g_work_ram)->buf + MISSION_WORK))->restart = 0;
        return;
    }
    {
        int i, row, column, done;
        /* Decode the next macroblocks. */
        column = job->col;
        row = job->row;
        done = job->done;
        for (i = 0; i < 20; i++) {
            char *dest = job->pixels;
            dest += (column * 8 + row * 16) * 4;
            jpeg_decode_next_macroblock(dest);
            column++;
            if (column >= job->cols) {
                row += job->step;
                column = 0;
            }
            if (++done >= job->total) {
                task->payload = 0;
                *job->slot = job->pixels;
                break;
            }
        }
        job->col = column;
        job->row = row;
        job->done = done;
    }
}

void mission_destination_window_task(void)
{
    Task *task = g_task_current;
    Window *w = (Window *)(task + 1);
    switch (g_mode_work.mode) {
    case SC_MISSION_STATE_MOVE_CURSOR:
    case SC_MISSION_STATE_SCROLL_MAP:
        if (w->id < 0) {
            w->menu[0] = 0;
            w->menu[1] = 0;
            w->menu[2] = 0;
            text_set_font(DIALOG_FONT);
            text_set_proportional(0);
            w->w = text_measure(g_mission_select_destination_texts[g_system.lang - 1]) + 16.0f;
            w->h = 34.0f;
            w->x = (float)((SC_SCREEN_WIDTH - (int)w->w) / 2);
            w->y = 40.0f;
            w->opened = 0;
            w->draw = 0;
            w->centered = 1;
            w->color = 0xc0000080;
            w->flags = 1;
            w->hidden = 0;
            w->id = menu_window_open(w->menu, 0, -2, g_match_pads[0]);
        } else if (w->st.v == SC_WINDOW_ACTIVE) {
            text_set_font(DIALOG_FONT);
            text_set_color(SC_COLOR_WHITE);
            text_set_depth(700.0f);
            text_printf_centered(w->x + w->w / 2.0f, w->y + 8.0f,
                                 g_mission_select_destination_texts[g_system.lang - 1]);
        }
        break;
    default:
        if (w->id >= 0 && (w->st.v == SC_WINDOW_ACTIVE || w->st.v == SC_WINDOW_OPENING))
            menu_window_close(w->id);
    }
    if (w->id >= 0) {
        w->st = menu_window_update(w->id, 600.0f);
        if (w->st.v == SC_WINDOW_FREE)
            w->id = -1;
    }
}

void mission_cursor_shadow_task(void)
{
    register Task *task;
    register unsigned alpha;
    int time;
    int unused_color;
    {
        Task *u = g_task_current;
        task = u;
        time = u->counter++;
    }
    if (time > 16) {
        task_destroy(task, SC_TASK_END);
        return;
    }
    alpha = (SHADOW_FRAMES - time) * 256 / SHADOW_FRAMES;
    if ((unsigned)alpha >= 256)
        alpha = SC_COLOR_MAX;
    alpha = SC_COLOR_OPAQUE | alpha << 16 | alpha << 8;
    mission_draw_icon(task->x, task->y, 299.0f - (float)time, 32.0f, 32.0f, 162, 34, 0, alpha,
                      SC_ICON_SHADE);
}

void mission_save_darken_task(void)
{
    unsigned color;
    int time;
    Quad quad;
    Task *task;
    task = g_task_current;
    if (g_mode_work.mode == SC_MISSION_STATE_SAVE) {
        time = task->payload++;
        if (time > DARKEN_FRAMES) {
            time = DARKEN_FRAMES;
            task->payload = DARKEN_FRAMES;
        }
    } else {
        time = task->payload--;
        if (time <= 0) {
            task_destroy(task, SC_TASK_END);
            return;
        }
    }
    quad.x0 = 0.0f;
    quad.y0 = 0.0f;
    quad.x1 = SC_SCREEN_WIDTH_F;
    quad.y1 = SC_SCREEN_HEIGHT_F;
    quad.z = 1000.0f;
    color = time * DARKEN_ALPHA / DARKEN_FRAMES << 24;
    render_fill_box(&quad, color, SC_LIST_TRANSLUCENT);
}

typedef struct {
    int idle, level;
} Dim;

void mission_screen_saver_task(void)
{
    Dim *dim;
    Quad quad;
    int level;
    unsigned color;
    dim = (Dim *)(g_task_current + 1);
    if (g_match_pads[0]->held != 0) {
        dim->idle = 0;
        if (dim->level > 0)
            dim->level = -dim->level;
        else if (dim->level < 0)
            dim->level++;
    } else if (dim->idle++ >= SAVER_WAIT_FRAMES) {
        if (++dim->level > SAVER_LEVEL_MAX)
            dim->level = SAVER_LEVEL_MAX;
        dim->idle--;
    } else if (dim->level < 0)
        dim->level++;
    if (dim->level != 0) {
        level = dim->level > 0 ? dim->level : -dim->level;
        quad.x0 = 0.0f;
        quad.y0 = 0.0f;
        quad.x1 = SC_SCREEN_WIDTH_F;
        quad.y1 = SC_SCREEN_HEIGHT_F;
        quad.z = 3433.0f;
        color = level * SAVER_ALPHA / SAVER_LEVEL_MAX << 24;
        render_fill_box(&quad, color, SC_LIST_TRANSLUCENT);
    }
}
