/* @unit 8c055e20-8c056900 -round=zero -speed */
/* Art gallery: one card in full size. */
#include "game/sc_ui_defs.h"

#define FADE_FRAMES 48
#define LINES_SHOWN 6
#define LINE_HEIGHT 21.333333f
#define TEXT_DEPTH 600.0f
#define ZOOM_SPEED 0.05f
#define MOVE_SPEED 4.0f
#define SCROLL_SPEED 0.125f
#define CAPTION_WIDTH 520.0f
#define CAPTION_BOTTOM 446.0f
#define CAPTION_COLOR 0xd0202060
#define TEXT_COLORS 8

#define AFTER_FADE_LIST 0 /* MENU.leaving */
#define AFTER_FADE_CARD 1

typedef struct {
    short id;
    char pad_002[198];
    char *text[1];
} Entry;
typedef struct {
    short count;
    char pad_002[262];
    Entry *entry[1];
} Table;
typedef struct {
    int state;
    int timer;
    char pad_008[0xC];
    int count;
    int leaving;
    char pad_01C[0x1C];
    int card_id;
    char pad_03C[0x10];
    int unk_4C;
    char pad_050[0x18];
    int cur;
    Table *table;
    unsigned refresh;
    char pad_074[0x90];
    int picture_lines;
    int picture_w;
    int picture_h;
    char pad_110[0x10];
    float zoom_max;
    float zoom_min;
    int win;
    int handle;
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
    char pad_00[0xC];
    float x, y, z;
    char pad_18[8];
    float sx, sy;
} Plane;
typedef struct {
    char pad_00[0xEC];
    int lang;
} System;
typedef struct {
    char pad_00000[0xD8198];
    Window window;
    char pad_D81D0[0x40];
    int held;
    int pressed;
    char pad_D8218[0x14];
    float scroll;
    float speed;
    int lines;
    char pad_D8238[0x20];
    char *line[256];
    int kind[256];
} Work;
typedef struct {
    char pad_000000[0x2C8000];
    char work[1];
} Net;
typedef struct {
    int state;
    int unk_04;
} Result;

extern Menu g_mode_work;
extern Plane g_scroll_plane;
extern Net *g_work_ram;
extern System g_system;
extern char g_mission_save[];
extern int g_vertex_buffer_desc[];
extern char g_text_alpha_mode;
extern char k_fmt_card_view_text_setup[], k_fmt_gallery_text_line[],
    k_fmt_card_view_text_line_more[], k_fmt_card_view_scroll_up_arrow[],
    k_fmt_card_view_scroll_down_arrow[];
extern void scroll_fit_image(int, int, int);
extern int text_wrap_lines(char *, char **, int, int);
extern void mission_text_parse_line_colors(char **, int *, int);
extern void fade_start(int, int);
extern void menu_window_close(int);
extern void sound_play_se(int, int, int, int);
extern int menu_window_open(Window *, int, int, int);
extern int gallery_is_card_owned(char *, int);
extern float math_floor(float);
extern void gallery_upload_current_picture(void);
extern Result menu_window_update(int, float);
extern int kmSetUserClipping(int *, int, int, int, int, int);
extern void text_set_color(unsigned);
extern void text_set_depth(float);
extern void text_printf(char *fmt, ...);
extern char *text_copy_line(char *, char *);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void scroll_draw(void);

#define MENU g_mode_work
#define PLANE g_scroll_plane
#define WORK ((Work *)(g_work_ram->work + 0x262000))

/* Shows one card in full size. The directions pan the picture, X and Y zoom it, A opens and closes the window with
 * the card's text, and the shoulder buttons go to the next or previous owned card.
 *
 * MENU.win is the state of the text window, MENU.count the frames since the picture began to fade out and
 * MENU.leaving what comes after the fade: back to the list, or another card. */
void gallery_state_card_view(void)
{
    float new_speed;
    float zoom;
    int j;
    int lines = MENU.picture_lines;
    float first_y;
    int left;
    Table *table = MENU.table;
    Result result;
    float y;
    int held;
    float scroll_pos;
    float x;
    int i;
    int line_count;
    float wave;
    int color;
    unsigned more;
    int right;
    register char buffer[256];
    Entry *entry = table->entry[MENU.cur];
    float speed;

    if (0 == MENU.timer) {
        /* First frame: fit the picture and wrap the text. */
        MENU.win = SC_WINDOW_FREE;
        scroll_fit_image(MENU.picture_w, MENU.picture_h, lines);
        PLANE.z = 100.0f;
        if (PLANE.sx > 1.0f)
            MENU.zoom_max = PLANE.sx;
        else
            MENU.zoom_max = 1.0f;
        if ((zoom = PLANE.sx) < 0.5f)
            MENU.zoom_min = zoom;
        else
            MENU.zoom_min = 0.5f;
        WORK->scroll = 0.0f;
        WORK->speed = 0.0f;
        WORK->lines = text_wrap_lines(entry->text[g_system.lang - 1], WORK->line, -1, 0);
        mission_text_parse_line_colors(WORK->line, WORK->kind, WORK->lines);
    }
    if (0 == MENU.count) {
        /* Input, once the fade in is over. */
        if (FADE_FRAMES < MENU.timer) {
            unsigned pressed = WORK->pressed;
            if (pressed & SC_PAD_CANCEL) {
                switch (MENU.win) {
                case SC_WINDOW_FREE:
                    MENU.count = 1;
                    fade_start(SC_FADE_TO_BLACK, FADE_FRAMES);
                    break;
                case SC_WINDOW_ACTIVE:
                    menu_window_close(MENU.handle);
                    MENU.win = SC_WINDOW_CLOSING;
                    break;
                default:
                    break;
                }
                sound_play_se(SC_SE_BANK_MENU, SC_SE_CANCEL, 0, SC_SE_VOICE_ANY);
            } else if (pressed & SC_PAD_A) {
                switch (MENU.win) {
                case SC_WINDOW_FREE:
                    if (entry->text) {
                        Window *w = &WORK->window;
                        int line_count = WORK->lines;
                        if (line_count > LINES_SHOWN)
                            line_count = LINES_SHOWN;
                        w->title = 0;
                        w->item_count = 0;
                        w->items = 0;
                        w->w = CAPTION_WIDTH;
                        w->h = (line_count * 21 + SC_ALIGN_32 & ~SC_ALIGN_32) + 60;
                        w->x = (SC_SCREEN_WIDTH_F - w->w) / 2.0f;
                        w->y = CAPTION_BOTTOM - w->h;
                        w->opened = 0;
                        w->draw = 0;
                        w->color = CAPTION_COLOR;
                        w->hidden = 0;
                        w->flags = 1;
                        MENU.handle = menu_window_open(w, 0, -2, 0);
                        MENU.win = SC_WINDOW_OPENING;
                    }
                    break;
                case SC_WINDOW_ACTIVE:
                    menu_window_close(MENU.handle);
                    MENU.win = SC_WINDOW_CLOSING;
                    sound_play_se(SC_SE_BANK_MENU, SC_SE_CANCEL, 0, SC_SE_VOICE_ANY);
                    break;
                }
            } else if (pressed & SC_PAD_PAGE_RIGHT) {
                int current = 1 + MENU.cur;
                for (;;) {
                    if (current >= table->count)
                        current = 0;
                    if (gallery_is_card_owned(g_mission_save, table->entry[current]->id))
                        break;
                    current += 1;
                }
                MENU.cur = current;
                MENU.card_id = table->entry[current]->id;
            decide:
                MENU.refresh = MENU.leaving = AFTER_FADE_CARD;
                fade_start(SC_FADE_TO_BLACK, FADE_FRAMES);
                MENU.count = 1;
                if (MENU.win) {
                    menu_window_close(MENU.handle);
                    MENU.win = SC_WINDOW_CLOSING;
                }
            } else if (pressed & SC_PAD_PAGE_LEFT) {
                int current = MENU.cur - 1;
                for (;;) {
                    if (current < 0)
                        current = table->count - 1;
                    if (gallery_is_card_owned(g_mission_save, table->entry[current]->id))
                        break;
                    current -= 1;
                }
                MENU.cur = current;
                MENU.card_id = table->entry[current]->id;
                if (0) /* SHC regalloc barrier */
                    MENU.card_id = 0;
                goto decide;
            }
            /* Zoom. */
            held = WORK->held;
            if (SC_PAD_X & held) {
                if ((PLANE.sx += ZOOM_SPEED) > MENU.zoom_max) {
                    PLANE.sx = MENU.zoom_max;
                    PLANE.sy = MENU.zoom_max;
                } else
                    PLANE.sy += ZOOM_SPEED;
            } else if (held & SC_PAD_Y) {
                if (MENU.zoom_min > (PLANE.sx -= ZOOM_SPEED)) {
                    PLANE.sx = MENU.zoom_min;
                    PLANE.sy = MENU.zoom_min;
                } else
                    PLANE.sy -= ZOOM_SPEED;
            }
            left = held & SC_PAD_UP;
            right = held & SC_PAD_DOWN;
            /* The directions pan the picture, or scroll the text by an eighth of a line per frame while the window
             * is open. */
            if (SC_WINDOW_ACTIVE != MENU.win) {
                if (left)
                    PLANE.y -= MOVE_SPEED;
                else if (right)
                    PLANE.y = MOVE_SPEED + PLANE.y;
                if (SC_PAD_LEFT & held)
                    PLANE.x -= MOVE_SPEED;
                else if (held & SC_PAD_RIGHT)
                    PLANE.x = PLANE.x + MOVE_SPEED;
                if (0.0f > PLANE.x)
                    PLANE.x = 0.0f;
                else if (PLANE.x > SC_SCREEN_WIDTH_F)
                    PLANE.x = SC_SCREEN_WIDTH_F;
                if (PLANE.y < 0.0f)
                    PLANE.y = 0.0f;
                else if (PLANE.y > SC_SCREEN_HEIGHT_F)
                    PLANE.y = SC_SCREEN_HEIGHT_F;
            } else {
                float scroll_pos = WORK->scroll;
                float base;
                base = math_floor(scroll_pos);
                if (scroll_pos - base == 0.0f) {
                    speed = 0.0f;
                    if (left) {
                        if (base > 0.0f)
                            speed = -SCROLL_SPEED;
                        else
                            speed = 0.0f;
                    } else if (right) {
                        if (base + (float)LINES_SHOWN < WORK->lines)
                            speed = SCROLL_SPEED;
                        else
                            speed = 0.0f;
                    }
                } else
                    speed = WORK->speed;
                WORK->scroll += speed;
                new_speed = speed;
                WORK->speed = new_speed;
            }
        }
    } else {
        /* Fading out. */
        line_count = MENU.count++;
        if (FADE_FRAMES < line_count) {
            switch (MENU.leaving) {
            case AFTER_FADE_LIST:
                fade_start(SC_FADE_FROM_BLACK, FADE_FRAMES);
                MENU.state = SC_GALLERY_CARD_LIST;
                break;
            case AFTER_FADE_CARD:
                if (0 == MENU.card_id) {
                    gallery_upload_current_picture();
                    MENU.timer = -1;
                    MENU.count = -1;
                    MENU.leaving = AFTER_FADE_LIST;
                    fade_start(SC_FADE_FROM_BLACK, FADE_FRAMES);
                } else
                    MENU.unk_4C = 1;
                break;
            }
        }
    }
    if (MENU.win) {
        result = menu_window_update(MENU.handle, 500.0f);
        MENU.win = result.state;
        if (SC_WINDOW_ACTIVE == MENU.win) {
            if (LINES_SHOWN < WORK->lines)
                more = 4;
            else
                more = 0;
            if (more)
                kmSetUserClipping(g_vertex_buffer_desc, 2, 0, 9, 19, 12);
            /* The text, clipped to the window: seven rows, the last one only partly visible. */
            kmSetUserClipping(g_vertex_buffer_desc, 4, 0, 9, 19, 12);
            x = 8.0f + WORK->window.x;
            scroll_pos = WORK->scroll;
            y = WORK->window.y - (scroll_pos - math_floor(scroll_pos)) * 21.0f + 30.0f;
            first_y = y;
            i = (int)WORK->scroll;
            color = i % TEXT_COLORS;
            text_set_color(SC_COLOR_WHITE);
            text_set_depth(TEXT_DEPTH);
            text_printf(k_fmt_card_view_text_setup);
            for (j = 0; j < LINES_SHOWN + 1; j++, y += LINE_HEIGHT) {
                if (i >= WORK->lines)
                    break;
                if (!more || 1 != j) {
                    g_text_alpha_mode = more;
                    if (1 == WORK->kind[i])
                        text_printf_centered(SC_SCREEN_CENTER_X, y,
                                             text_copy_line(buffer, WORK->line[i]));
                    else
                        text_printf(k_fmt_gallery_text_line, x, y,
                                    text_copy_line(buffer, WORK->line[i]));
                }
                if (++color >= TEXT_COLORS)
                    color = 0;
                i++;
            }
            if (more) {
                /* With scrolling text the second row is drawn on its own, with other alpha settings. */
                y = first_y;
                i = (int)WORK->scroll;
                color = i % TEXT_COLORS;
                i++;
                if (++color >= TEXT_COLORS)
                    color = 0;
                y += LINE_HEIGHT;
                g_text_alpha_mode = 4;
                if (WORK->kind[i] == 1)
                    text_printf_centered(SC_SCREEN_CENTER_X, y,
                                         text_copy_line(buffer, WORK->line[i]));
                else
                    text_printf(k_fmt_card_view_text_line_more, x, y,
                                text_copy_line(buffer, WORK->line[i]));
            }
            y = WORK->window.y + 6.0f;
            /* Arrows for text above and below. */
            wave = MENU.timer >> 2 & 3;
            if (WORK->scroll > 0.0f)
                text_printf(k_fmt_card_view_scroll_up_arrow, 320.0f, y - wave, TEXT_DEPTH);
            if ((float)LINES_SHOWN + WORK->scroll < WORK->lines)
                text_printf(k_fmt_card_view_scroll_down_arrow, 320.0f, y + wave + 156.0f,
                            TEXT_DEPTH);
        }
    }
    scroll_draw();
}
