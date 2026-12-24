/* @unit 8c0597c0-8c05aaa0 @fill NOP -round=zero -speed */
/* Mission mode: starts the map and its windows. */
#include "game/sc_ui_defs.h"

#define TAG_LENGTH 8
#define FADE_FRAMES 32
#define TASK_COUNT 64
#define LIST_END 255
#define TILE_SIZE 64
#define TILE_BYTES 4096
#define MAP_TILES 80 /* ten columns of eight */
#define MAP_COLUMNS 10
#define PLANE_COLUMNS 16
#define PALETTE_COLORS 16
#define SCREEN_LEFT 8.0f /* the menu stays inside these */
#define SCREEN_RIGHT 632.0f
#define SCREEN_TOP 64.0f
#define SCREEN_BOTTOM 300
#define MENU_ROW_HEIGHT 16
#define MENU_COLOR 0xd0202060

typedef struct {
    int cost;
    short icon;
    char points, extra;
    char **title; /* 0x08 */
    char **text;
    char **name; /* 0x10 */
} Mission;
typedef struct {
    short place, page, x, y, z;
    char count, hidden;
    short id[1];
} Page;
typedef struct {
    int count, offset;
    char data[1];
} Texture;
typedef struct {
    int unk_00;
    short count;
    short missions;
    int arrow_texture, cursor_texture, tile161_texture, place_texture, tile165_texture,
        tile169_texture, tile170_texture;
    Texture *map[3]; /* 0x24 */
    Page *page[20]; /* 0x30 */
    Mission *mission[1]; /* 0x80 */
} Book;
typedef struct {
    int state;
    int timer;
    char tag[0x18]; /* 0x08 */
    int heap; /* 0x20 */
    int unk_24;
    Book *book; /* 0x28 */
    float scroll;
    int unk_30;
    int page; /* 0x34 */
    int hovered_place;
    int chosen_place;
    int hovered_arrow;
    int unk_44;
    int popup_cursor;
    float x, y; /* 0x4C */
} Menu;
typedef struct {
    int title;
    int rows;
    char **line;
    float x, y, w, h;
    int opened;
    int draw;
    int centered;
    unsigned color;
    int unk_2C;
    int flags;
    int hidden;
} Box;
typedef struct {
    int handle, state, unk_08;
    Box box;
} Window;
typedef struct {
    char unk_00[0x20];
    float x, y, z;
    char unk_2C[0xC];
    int counter, payload;
} Task;
typedef struct {
    char *map[3];
    int unk_0C;
    Window window[4]; /* 0x10 */
    int next; /* 0x120 */
    char pad_124[0x420];
    Task *task; /* 0x544 */
    int unk_548;
    char pool[1]; /* 0x54C */
} Work;
typedef struct {
    char pad_000000[0x2C8000];
    char work[1];
} Net;
typedef struct {
    unsigned short held, pressed;
} Pad;
typedef struct {
    char pad_00[16];
    int enabled;
} Mode;
typedef struct {
    char pad_00[10];
    short page;
    short x, y; /* 0x0C */
    char pad_10[104];
    unsigned short plays[200]; /* 0x78 */
    unsigned short clear[200]; /* 0x208 */
    short tx, ty, tz; /* 0x398 */
    short unk_39E;
    int last_place_opened;
    char at, step; /* 0x3A4 */
} Flags;
typedef struct {
    Page *page;
    char unk_04[0x40];
    int handle; /* 0x44 */
    int unk_48;
    int id;
    short sel; /* 0x50 */
    short dim;
    short is_new;
    short hidden;
} Marker;
typedef struct {
    int unk_00[2];
    unsigned mode;
    int unk_0C[13];
} Cell;
typedef struct {
    short next_cell, unk_02, unk_04, unk_06;
    int unk_08;
    float x, y, z;
    char unk_18[24];
    Cell cell[224]; /* 0x30 */
    char tile[8][16]; /* 0x3830 */
} Screen;
typedef struct {
    char unk_00[12];
    float depth, scale_x, scale_y;
} View;

typedef struct {
    int v;
} One;
typedef struct {
    char pad_000[0x130];
    int unk_130;
    char pad_134[0x10C];
    int unk_240;
    char pad_244[0x3C];
    int unk_280;
} System;
extern Net *g_work_ram;
extern Menu g_mode_work;
extern volatile char g_mission_entry_tag;
extern int g_mission_state_timer, g_mission_heap, g_mission_map_scroll_step, g_mission_page_index,
    g_mission_menu_cursor;
extern Book *g_mission_book;
extern float g_mission_map_scroll_x, g_mission_cursor_x, g_mission_cursor_y;
extern Pad *g_match_pads[2];
extern Mode g_mission_popup_mission_row[];
extern char *g_mission_popup_menu_rows[];
extern Task *g_task_current;
extern Flags g_mission_save;
extern struct {
    unsigned short plays[200];
} g_mission_play_counts;
extern unsigned short g_mission_win_counts[];
extern unsigned char k_save_initial_missions[];
extern volatile char k_task_name_mission_map_place, k_task_name_mission_map_wandering_place,
    k_task_name_mission_map_left_arrow, k_task_name_mission_map_right_arrow,
    k_task_name_mission_picture_decode, k_task_name_mission_destination_window,
    k_task_name_mission_screen_saver, k_task_name_mission_cursor_shadow;
extern char k_str_mission_from_gallery_tag[], k_str_mission_to_ending_tag[],
    k_str_mission_mode_tag[];
extern volatile char k_task_name_mission_map_root;
extern int g_system_load_end, g_help_text_enabled, g_system_pause_player;
extern volatile int g_system_load_done;
extern short g_menu_help_hidden;
extern int g_fighters[], g_fighter_2p[];
extern View g_text_layout;
extern Screen g_scroll_plane;

extern int strncmp(char *, char *, int);
extern char *strncpy(char *, char *, int);
extern Task *task_create(int, int, void (*)(void), char *);
extern void mission_map_root_task(void);
extern void mission_map_place_task(void), mission_map_wandering_place_task(void),
    mission_map_page_arrow_task(void), mission_picture_decode_task(void),
    mission_destination_window_task(void), mission_screen_saver_task(void),
    mission_cursor_shadow_task(void);
extern int mission_is_unlocked(Flags *, int);
extern int mission_is_place_open(Flags *, int);
extern void mission_set_place_flag(Flags *, int, int);
extern void mission_set_unlock_flag(Flags *, int, int);
extern void mission_draw_icon(float, float, float, float, float, int, int, int, unsigned, int);
extern void scroll_draw(void);
extern void file_queue_abort(void);
extern void bgm_fade_in(int);
extern void fade_start(int, int);
extern void mode_change(int);
extern void memory_clear_words(void *, int);
extern void task_pool_init(void *, int);
extern void fighter_invalidate_loaded_files(int *);
extern void mission_save_init(Flags *);
extern void game_exit_if_requested(void);
extern void palette_load(void *, int, int, int);
extern void scroll_reset(void);
extern unsigned short scroll_load_texture(int, int, int, int, char *);
extern void texture_set_page(int);
extern void match_assign_sides(void);
extern void menu_window_clear_all(void);
extern void bgm_play(int);
extern int menu_window_open(Box *, int, int, Pad *);
extern void menu_window_close(int);

#define MENU g_mode_work
#define FLAGS g_mission_save
#define WORK ((Work *)(g_work_ram->work + 0x262000))
#define NAME(x) ((char *)&(x))

/* The root task of the mission map. On its first frame it creates a task for every place, the wandering place, the
 * two page arrows, the picture decoder, the destination window and the screen saver; after that it draws the map
 * and the cursor.
 *
 * A place is marked new if it has an unlocked mission that was never played, other than the ones that are open
 * from the start. */
void mission_map_root_task(void)
{
    Task *task = g_task_current;
    if (task->counter++ == 0) {
        Book *book = MENU.book;
        Flags *flags = &FLAGS;
        Page *page;
        Marker *marker;
        int i, j;
        /* The fixed places; the last page is the wandering one. */
        for (i = 0; i < book->count - 1; i++) {
            page = book->page[i];
            task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, mission_map_place_task,
                               NAME(k_task_name_mission_map_place));
            marker = (Marker *)(task + 1);
            marker->page = page;
            marker->handle = -1;
            marker->id = page->place;
            marker->is_new = 0;
            marker->dim = 0;
            marker->hidden = page->hidden;
            task->x = (float)(page->page * SC_SCREEN_WIDTH + page->x);
            task->y = (float)page->y;
            task->z = (float)page->z;
            if (0)
                flags->page = 0; /* SHC regalloc barrier */
            for (j = 0; j < page->count; j++) {
                if (mission_is_unlocked(&FLAGS, page->id[j])) {
                    if (flags->plays[page->id[j]] == 0) {
                        int found, k;
                        k = found = 0;
                        for (;;) {
                            if (k_save_initial_missions[k] != LIST_END) {
                                if (flags->clear[page->id[j]] == 0)
                                    marker->dim = 1;
                                if (page->id[j] == k_save_initial_missions[k]) {
                                    found = 1;
                                    break;
                                }
                                k++;
                            } else
                                break;
                        }
                        if (!found) {
                            marker->is_new = 1;
                            marker->dim = 1;
                            break;
                        }
                    } else if (flags->clear[page->id[j]] == 0)
                        marker->dim = 1;
                }
            }
        }
        task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, mission_map_wandering_place_task,
                           NAME(k_task_name_mission_map_wandering_place));
        marker = (Marker *)(task + 1);
        /* The wandering place, where the save data has it. */
        page = book->page[book->count - 1];
        marker->page = page;
        marker->handle = -1;
        marker->id = book->count - 1;
        marker->is_new = 0;
        task->x = (float)flags->tx;
        task->y = (float)flags->ty;
        task->z = (float)flags->tz;
        for (j = 0; j < page->count; j++) {
            if (mission_is_unlocked(&FLAGS, page->id[j]) &&
                g_mission_play_counts.plays[page->id[j]] == 0) {
                marker->is_new = 1;
                break;
            }
        }
        marker = (Marker *)(task_create(SC_TASK_KIND_SELF_DRAWN, 1, mission_map_page_arrow_task,
                                        NAME(k_task_name_mission_map_left_arrow)) +
                            1);
        marker->handle = -1;
        marker->sel = -1;
        marker = (Marker *)(task_create(SC_TASK_KIND_SELF_DRAWN, 1, mission_map_page_arrow_task,
                                        NAME(k_task_name_mission_map_right_arrow)) +
                            1);
        marker->handle = -1;
        marker->sel = 1;
        task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, mission_picture_decode_task,
                           NAME(k_task_name_mission_picture_decode));
        if (task)
            task->counter = -1;
        if (0)
            task->payload = -1; /* SHC regalloc barrier */
        task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, mission_destination_window_task,
                           NAME(k_task_name_mission_destination_window));
        if (task) {
            marker = (Marker *)(task + 1);
            marker->handle = -1;
        }
        task_create(SC_TASK_KIND_SELF_DRAWN, 1, mission_screen_saver_task,
                    NAME(k_task_name_mission_screen_saver));
    } else
        task->counter--;
    /* Every frame: the cursor, its shadow and the map. */
    mission_draw_icon(MENU.x + 16.0f, MENU.y + 16.0f, 300.0f, 32.0f, 32.0f, 162, 34, 0,
                      SC_COLOR_WHITE, SC_ICON_ALPHA);
    task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, mission_cursor_shadow_task,
                       NAME(k_task_name_mission_cursor_shadow));
    if (task) {
        task->x = MENU.x + 16.0f;
        task->y = MENU.y + 16.0f;
    }
    scroll_draw();
    if (MENU.state != SC_MISSION_STATE_SELECT && MENU.state != SC_MISSION_STATE_GOTO_GALLERY) {
        MENU.hovered_place = -1;
        MENU.chosen_place = -1;
        MENU.hovered_arrow = 0;
    }
}


#pragma inline(reloc)
static void reloc(int *link, Book *book)
{
    int v = *link;
    v += (int)book;
    *link = v;
}

#define FIX(x)                           \
    p = (int *)x;                        \
    if (p) {                             \
        p = (int *)((int)p + (int)book); \
        x = (char **)p;                  \
        for (k = 0; k < 4; k++) {        \
            v = *p;                      \
            v += (int)book;              \
            *p = v;                      \
            p++;                         \
        }                                \
    }

/* Sets up mission mode: loads the mission book, the map textures and the save data, opens the places and missions
 * the player has earned, and decides what the map starts with.
 *
 * g_mission_entry_tag is a text left in memory by the mode before this one. It says whether the player comes from
 * the gallery (kind 0), is on the way to the ending, or comes from anywhere else (kind 1). */
void mission_mode_init(void)
{
    int kind;
    int heap;
    Book *book;
    Flags *save;
    int i, j, k, map_no;
    int first;
    Texture *picture;

    if (strncmp(NAME(g_mission_entry_tag), k_str_mission_from_gallery_tag, TAG_LENGTH) == 0)
        kind = 0;
    else if (strncmp(NAME(g_mission_entry_tag), k_str_mission_to_ending_tag, TAG_LENGTH) == 0) {
        file_queue_abort();
        MENU.state = SC_MISSION_STATE_ENDING;
        g_mission_state_timer = 0;
        bgm_fade_in(0);
        fade_start(SC_FADE_FROM_BLACK, FADE_FRAMES);
        mode_change(SC_MODE_MISSION);
        return;
    } else
        kind = 1;
    /* Clear the work memory and create the root task. */
    book = (Book *)(((int)g_work_ram + SC_ALIGN_32) & ~SC_ALIGN_32);
    heap = (int)*(char **)&g_system_load_end;
    memory_clear_words(&MENU, 304);
    memory_clear_words(WORK, 18252);
    strncpy(NAME(g_mission_entry_tag), k_str_mission_mode_tag, TAG_LENGTH);
    g_mission_book = book;
    g_mission_menu_cursor = kind ? 1 : 2;
    task_pool_init(WORK->pool, TASK_COUNT);
    WORK->task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, mission_map_root_task,
                             NAME(k_task_name_mission_map_root));
    (void)WORK->window[0].handle;
    for (i = 0; i < 4; i++)
        WORK->window[i].handle = -1;
    fighter_invalidate_loaded_files(g_fighters);
    fighter_invalidate_loaded_files(g_fighter_2p);
    g_text_layout.depth = 700.0f;
    g_text_layout.scale_x = 1.0f;
    g_text_layout.scale_y = 1.0f;
    heap = (heap + SC_ALIGN_32) & ~SC_ALIGN_32;
    mission_save_init(&FLAGS);
    save = &FLAGS;
    if (0)
        save++; /* SHC regalloc barrier */
    g_mission_cursor_x = (float)save->x;
    g_mission_cursor_y = (float)save->y;
    g_mission_page_index = save->page;
    g_mission_map_scroll_x = (float)(save->page * SC_SCREEN_WIDTH);
    /* The book is loaded: turn its file offsets into pointers. */
    while (*(int *)&g_system_load_done == 0)
        game_exit_if_requested();
    for (i = 0; i < 3; i++)
        if (book->map[i]) {
            int v = (int)book->map[i];
            v += (int)book;
            book->map[i] = (Texture *)v;
        }
    for (i = 0; i < book->count; i++) {
        int v = (int)book->page[i];
        v += (int)book;
        book->page[i] = (Page *)v;
    }
    for (i = 0; i < book->missions; i++) {
        Mission *mission;
        int *p, v;
        mission = book->mission[i];
        mission = (Mission *)((int)mission + (int)book);
        book->mission[i] = mission;
        FIX(mission->title);
        FIX(mission->text);
        FIX(mission->name);
    }
    /* Put the wandering place where the save data has it. */
    book->page[book->count - 1]->page = save->tx / SC_SCREEN_WIDTH;
    book->page[book->count - 1]->x = save->tx % SC_SCREEN_WIDTH;
    book->page[book->count - 1]->y = save->ty;
    if (0)
        save->page = 0; /* SHC regalloc barrier */
    book->page[book->count - 1]->z = save->tz;
    for (i = 0; i < 3; i++)
        WORK->map[i] = book->map[i]->data;
    /* The map picture: 80 cells of 64 by 64 pixels. */
    picture = book->map[0];
    {
        int palette = (int)picture;
        palette += picture->offset;
        palette_load((void *)palette, 256, 128, 0);
    }
    map_no = g_mission_page_index;
    scroll_reset();
    for (i = 0; i < book->map[map_no]->count; i++) {
        scroll_load_texture(TILE_SIZE, TILE_SIZE, SC_TEXTURE_PALETTE_8BIT, 1,
                            WORK->map[map_no] + i * TILE_BYTES);
        g_scroll_plane.cell[i].mode |= 0x2000000;
    }
    first = map_no * SC_SCREEN_WIDTH;
    for (i = 0; i < MAP_TILES; i++)
        g_scroll_plane
            .tile[i / MAP_COLUMNS][(i % MAP_COLUMNS + first / TILE_SIZE) % PLANE_COLUMNS] = i;
    g_scroll_plane.x = (float)(512 - first);
    g_scroll_plane.y = 512.0f;
    g_scroll_plane.z = 100.0f;
    g_scroll_plane.unk_04 = 1;
    g_mission_map_scroll_step = 0;
    g_mission_heap = heap;
    /* The icons. */
    texture_set_page(14);
    g_scroll_plane.next_cell = 160;
    picture = (Texture *)(book->arrow_texture + (int)book);
    scroll_load_texture(TILE_SIZE, TILE_SIZE, SC_TEXTURE_PALETTE_4BIT, 1, picture->data);
    palette_load((char *)picture + picture->offset, 512, PALETTE_COLORS, 0);
    g_scroll_plane.next_cell = 162;
    picture = (Texture *)(book->cursor_texture + (int)book);
    scroll_load_texture(TILE_SIZE, TILE_SIZE, SC_TEXTURE_PALETTE_4BIT, 1, picture->data);
    palette_load((char *)picture + picture->offset, 544, PALETTE_COLORS, 0);
    g_scroll_plane.next_cell = 161;
    picture = (Texture *)(book->tile161_texture + (int)book);
    scroll_load_texture(TILE_SIZE, TILE_SIZE, SC_TEXTURE_PALETTE_4BIT, 1, picture->data);
    palette_load((char *)picture + picture->offset, 528, PALETTE_COLORS, 0);
    g_scroll_plane.next_cell = 164;
    picture = (Texture *)(book->place_texture + (int)book);
    scroll_load_texture(TILE_SIZE, TILE_SIZE, SC_TEXTURE_PALETTE_4BIT, 1, picture->data);
    palette_load((char *)picture + picture->offset, 560, PALETTE_COLORS, 0);
    g_scroll_plane.next_cell = 165;
    picture = (Texture *)(book->tile165_texture + (int)book);
    for (i = 0; i < picture->count; i++)
        scroll_load_texture(TILE_SIZE, TILE_SIZE, SC_TEXTURE_PALETTE_4BIT, 1,
                            picture->data + i * TILE_BYTES / 2);
    palette_load((char *)picture + picture->offset, 576, PALETTE_COLORS, 0);
    g_scroll_plane.next_cell = 169;
    picture = (Texture *)(book->tile169_texture + (int)book);
    scroll_load_texture(TILE_SIZE, TILE_SIZE, SC_TEXTURE_PALETTE_4BIT, 1, picture->data);
    palette_load((char *)picture + picture->offset, 592, PALETTE_COLORS, 0);
    g_scroll_plane.next_cell = 170;
    {
        Texture *tiles = (Texture *)(book->tile170_texture + (int)book);
        for (i = 0; i < tiles->count; i++)
            scroll_load_texture(TILE_SIZE, TILE_SIZE, SC_TEXTURE_PALETTE_4BIT, 1,
                                tiles->data + i * TILE_BYTES / 2);
        palette_load((char *)tiles + tiles->offset, 608, PALETTE_COLORS, 0);
    }
    if (save->step > 0) {
        /* A mission was won: unlock the ones it leads to. */
        char at = save->at;
        if (at < book->count) {
            Page *page = book->page[at];
            int left;
            int start_index = save->step - 1;
            Mission *mission = book->mission[page->id[start_index]];
            for (j = start_index + 1, left = mission->extra; j < page->count && left > 0;
                 j++, left--)
                mission_set_unlock_flag(&FLAGS, page->id[j], 1);
        }
        save->at = 0;
        save->step = 0;
    }
    g_menu_help_hidden = g_help_text_enabled == 0;
    for (;;) {
        break;
    }
    match_assign_sides();
    menu_window_clear_all();
    g_system_pause_player = 0;
    if (kind != 2)
        WORK->next = SC_MISSION_STATE_POPUP_MENU;
    else {
        MENU.state = WORK->next = SC_MISSION_STATE_ENDING;
    }
    /* Every main mission of the first long place is cleared: show the farewell message. */
    if (save->last_place_opened == 0) {
        Book *tiles = g_mission_book;
        int open = 0;
        for (i = 0; i < tiles->count; i++) {
            Page *p = tiles->page[i];
            if (p->hidden)
                continue;
            if (p->count <= 4)
                continue;
            for (j = 0; j < p->count - 3; j++) {
                if (save->clear[p->id[j]] == 0) {
                    open = 1;
                    break;
                }
            }
            break;
        }
        if (!open)
            WORK->next = SC_MISSION_STATE_FAREWELL;
    }
    {
        Book *tiles = g_mission_book;
        int open = 0;
        /* All main missions everywhere are cleared: open the Chaos Gate... */
        if (!mission_is_place_open(&FLAGS, tiles->count - 1)) {
            for (i = 0; !open && i < tiles->count - 1; i++) {
                Page *p = tiles->page[i];
                if (p->hidden)
                    continue;
                if (!mission_is_place_open(&FLAGS, i)) {
                    open = 1;
                    break;
                }
                for (j = 0; j < p->count - 3; j++) {
                    if (save->clear[p->id[j]] == 0) {
                        open = 1;
                        break;
                    }
                }
            }
            if (!open) {
                mission_set_place_flag(&FLAGS, tiles->count - 1, 1);
                mission_set_unlock_flag(&FLAGS, tiles->page[tiles->count - 1]->id[0], 1);
                WORK->next = SC_MISSION_STATE_CHAOS_GATE;
                save->last_place_opened = 1;
            }
        } else if (!mission_is_unlocked(&FLAGS, tiles->page[tiles->count - 1]->id[1])) {
            for (i = 0; !open && i < tiles->count - 1; i++) {
                Page *p = tiles->page[i];
                if (p->hidden)
                    continue;
                for (j = 0; j < p->count - 2; j++) {
                    if (save->clear[p->id[j]] == 0) {
                        open = 1;
                        break;
                    }
                }
            }
            /* ...and its second mission, once the extra missions but one are cleared as well. */
            if (!open && g_mission_win_counts[tiles->page[tiles->count - 1]->id[0]] > 0)
                mission_set_unlock_flag(&FLAGS, tiles->page[tiles->count - 1]->id[1], 1);
        } else if (save->clear[tiles->page[tiles->count - 1]->id[1]] >= 1) {
            for (i = 0; i < tiles->count; i++) {
                Page *p = tiles->page[i];
                if (p->hidden)
                    continue;
                for (j = 0; j < p->count; j++)
                    mission_set_unlock_flag(&FLAGS, p->id[j], 1);
            }
        }
    }
    bgm_fade_in(0);
    fade_start(SC_FADE_FROM_BLACK, FADE_FRAMES);
    mode_change(SC_MODE_MISSION);
}


void mission_state_popup_wait(void)
{
    if (MENU.timer > 1) {
        if (MENU.hovered_place >= 0)
            g_mission_popup_mission_row->enabled = 1;
        else {
            g_mission_popup_mission_row->enabled = 0;
            if (MENU.popup_cursor == 1)
                MENU.popup_cursor = 0;
        }
        MENU.state = WORK->next;
        if (MENU.state != SC_MISSION_STATE_CHAOS_GATE && MENU.state != SC_MISSION_STATE_ENDING)
            bgm_play(SC_BGM_MISSION);
    }
}


void mission_state_popup_menu(void)
{
    if (WORK->window[0].handle < 0) {
        Box *box = &WORK->window[0].box;
        float x;
        box->title = 0;
        box->rows = 6;
        box->line = g_mission_popup_menu_rows;
        if (320.0f - (x = MENU.x) > 0.0f)
            x += 100.0f;
        else
            x += -268.0f;
        box->x = x;
        box->y = MENU.y + -10.0f;
        box->w = 168.0f;
        box->h = -1.0f;
        if (box->x < SCREEN_LEFT)
            box->x = SCREEN_LEFT;
        else if (box->x + box->w > SCREEN_RIGHT)
            box->x = SCREEN_RIGHT - box->w;
        if (box->y < SCREEN_TOP)
            box->y = SCREEN_TOP;
        else if (box->y + (float)(box->rows * MENU_ROW_HEIGHT) > (float)SCREEN_BOTTOM)
            box->y = (float)(SCREEN_BOTTOM - box->rows * MENU_ROW_HEIGHT);
        box->opened = 0;
        box->draw = 0;
        box->centered = 1;
        box->color = MENU_COLOR;
        box->flags = 1;
        box->hidden = 0;
        if (MENU.popup_cursor == 1 && g_mission_popup_mission_row->enabled == 0)
            MENU.popup_cursor = 0;
        WORK->window[0].handle = menu_window_open(box, MENU.popup_cursor, -2, g_match_pads[0]);
        MENU.popup_cursor = 1;
    } else if (WORK->window[0].state == SC_WINDOW_ACTIVE)
        if (g_match_pads[0]->pressed & (SC_PAD_START | SC_PAD_CANCEL)) {
            int id = WORK->window[0].handle;
            menu_window_close(id);
            MENU.state = SC_MISSION_STATE_MOVE_CURSOR;
        }
}
