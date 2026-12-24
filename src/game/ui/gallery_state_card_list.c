/* @unit 8c054ca0-8c055e20 -round=zero -speed */
/* Art gallery: the list of cards in a set. */
#include "game/sc_ui_defs.h"

#define FADE_FRAMES 48
#define CARDS_PER_ROW 8
#define CARD_STEP_X 78
#define CARD_STEP_Y 76
#define CARD_LEFT 15
#define CARD_TOP 64
#define SCREEN_LEFT 8.0f /* the dialog stays inside these */
#define SCREEN_RIGHT 632.0f
#define EXIT_FRAMES 30
#define EXIT_FADE_FRAMES 16
#define BGM_FADE_FRAMES 256
#define LEVEL_NORMAL 128 /* brightness of a card that is not chosen */
#define TOO_DEAR_COLOR 0xffe80000
#define CHOICE_COLOR_OFF 0xff8b8b8b
#define BACKGROUND_DARK 0xff606060
#define CARD_FRAME_WIDTH 72.0f
#define CARD_FRAME_HEIGHT 56.0f
#define DIALOG_FONT 4

#define LIST_CHOOSE 0 /* MENU.step */
#define LIST_ASK 1 /* the "buy it?" window is open */
#define LIST_SHOW_CARD 2 /* the new card is shown */
#define LIST_CLOSE_WINDOW 3
#define LIST_LEAVE 4 /* for the list of sets */
#define LIST_OPEN_CARD 5 /* in full size */
#define LIST_UNLOCKED 6 /* the purchase also unlocked something */

typedef struct {
    short id;
    char pad_02[2];
    int price;
    char name[4][48];
} Page;
typedef struct {
    short count;
    char unk_2;
    char unk_3;
    int price;
    char name[4][64];
    Page *page[1];
} Entry;
typedef struct {
    int count;
    int unk_4;
    int background;
    Entry *entry[1];
} Album;
typedef struct {
    int state;
    int timer;
    char pad_08[8];
    int purchased;
    int count;
    int leaving;
    char pad_1C[8];
    Album *album;
    int step;
    int from_mission;
    int total_cards;
    int task;
    int card_id;
    char pad_3C[4];
    int reload_background;
    int unk_44;
    int unk_48;
    int unk_4C;
    int background_loaded;
    int owned_cards;
    int unk_58;
    int top;
    int category_count;
    int first_line;
    int cur;
    Entry *entry;
    int refresh;
    int texture[32];
    int ask;
    int answer;
    int rows;
    char pad_100[0x12C - 0x100];
    int dialog;
} Menu;
typedef struct {
    int unk_00;
    int coins;
} Flags;
typedef struct {
    int title;
    int item_count;
    void *items;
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
    char pad_00000[0x96000];
    char image[33][0x2000];
    char pad_D8000[0x100];
    int slot[6];
    int seen[32];
    Window window;
    char pad_D81D0[0xD820C - 0xD81D0];
    int unk_D820C;
    int unk_D8210;
    int held;
    int pressed;
    int unk_D821C;
    int unk_D8220;
    char pad_D8224[0x834];
    int order_index;
    int unk_D8A5C;
    short order[0x3EC];
    char line[32][128];
} Work;
typedef struct {
    char pad_000000[0x2C8000];
    char work[1];
} Net;
typedef struct {
    int state;
    int unk_04;
} Result;
typedef struct {
    int unk_00;
    int unk_04;
    unsigned choice;
} Dialog;
typedef struct {
    float unk_00;
    float x, y;
    int no;
    int is_new;
} Card;
typedef struct {
    char pad_00[0x20];
    float x, y;
    char pad_28[0x18];
    Card card;
} Task;

extern Menu g_mode_work;
extern Net *g_work_ram;
extern Flags g_mission_save;
typedef struct {
    char pad_00[0xAC];
    char blink;
    char pad_B0[0xEC - 0xAD];
    int lang;
} System;
extern System g_system;
extern int g_task_current;
extern short g_scroll_plane;
extern float g_scroll_plane_depth;
extern unsigned g_scroll_plane_color;
extern char *g_gallery_menu_texts[][4];
extern int g_gallery_buy_menu_rows[];
extern char *g_gallery_card_bought_formats[], *g_gallery_card_available_formats[],
    *g_gallery_card_too_expensive_formats[];
extern char k_task_name_gallery_card_get[], k_fmt_card_number_and_name[],
    k_fmt_card_caption_setup[], k_fmt_card_list_unknown[], k_fmt_card_number_unknown[];
extern char k_fmt_card_number[], k_fmt_card_price[], k_fmt_card_price_unit[];
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void text_printf(char *fmt, ...);
extern int gallery_count_owned_in_set(Entry *);
extern int gallery_is_card_owned(Flags *, int);
extern void gallery_set_card_owned(Flags *, int, int);
extern int mission_grant_rewards(Page *);
extern void gallery_upload_current_picture(void);
extern void gallery_draw_card_thumbnail(int x, int y, int no, unsigned level, float z, float scale);
extern void texture_set_page(int);
extern int scroll_load_texture(int, int, int, unsigned, char *);
extern void scroll_fit_image(int, int, int);
extern void fade_start(int, int);
extern Task *task_create(int, int, void (*)(void), char *);
extern void gallery_card_get_task(void);
extern void sound_play_se(int, int, int, int);
extern int rand(void);
extern void midi_fade_out(int);
extern void menu_draw_bevel_box(float x, float y, float w, float h, float z, unsigned color);
extern int strlen(char *);
extern int sprintf(char *, char *, ...);
extern int menu_window_open(Window *, int, int, int);
extern Dialog *menu_window_get(int);
extern void menu_window_close(int);
extern Result menu_window_update(int, float);
extern void text_set_font(int);
extern void text_set_depth(float);
extern void text_set_color(unsigned);
extern void text_set_proportional(int);
extern void gallery_draw_points(void);
extern void gallery_draw_card_count(int, int, int);
extern void scroll_draw(void);

#define MENU g_mode_work
#define BASE (g_work_ram->work + 0x262000)
#define WORK ((Work *)BASE)
#define FLAGS g_mission_save
#define LANG (g_system.lang - 1)

/* Shows the cards of one set as thumbnails, eight to a row, and sells the ones the player lacks. A card has its
 * own price; the entry after the last card is a random one at the price of the set.
 *
 * MENU.step is one of LIST_*. */
void gallery_state_card_list(void)
{
    Entry *entry = MENU.entry;
    int moved = 0;
    int i;

    if (MENU.timer == 0) {
        /* First frame: background picture and fade. */
        if (MENU.reload_background && MENU.album->background) {
            texture_set_page(0);
            g_scroll_plane = 0;
            scroll_load_texture(SC_SCREEN_WIDTH, SC_SCREEN_HEIGHT, SC_TEXTURE_YUV, 0, BASE);
            scroll_fit_image(SC_SCREEN_WIDTH, SC_SCREEN_HEIGHT, 0);
            g_scroll_plane_depth = 100.0f;
            MENU.reload_background = 0;
        }
        MENU.rows = entry->count;
        MENU.step = LIST_CHOOSE;
        fade_start(SC_FADE_FROM_BLACK, FADE_FRAMES);
        WORK->unk_D8220 = 0;
    }
    text_set_color(SC_COLOR_WHITE);
    text_set_font(DIALOG_FONT);
    text_set_depth(600.0f);
    text_set_proportional(1);
    text_printf_centered(SC_SCREEN_CENTER_X, 32.0f, WORK->line[29]);
    text_set_proportional(0);
    switch (MENU.step) {
    case LIST_LEAVE:
        if (MENU.count++ > FADE_FRAMES)
            MENU.state = SC_GALLERY_CATEGORY_LIST;
        break;
    case LIST_OPEN_CARD:
        if (MENU.count++ > FADE_FRAMES) {
            if (MENU.card_id == 0) {
                gallery_upload_current_picture();
                MENU.state = SC_GALLERY_CARD_VIEW;
                if (0)
                    MENU.ask = 0; /* SHC regalloc barrier */
                fade_start(SC_FADE_FROM_BLACK, FADE_FRAMES);
            } else
                MENU.unk_4C = 1;
        }
        break;
    case LIST_CHOOSE:
        if (MENU.timer > FADE_FRAMES) {
            /* A or X: open an owned card, or ask whether to buy it. B leaves. */
            int held = WORK->held;

            if (held & SC_PAD_DECIDE) {
                int price;
                Page *page = entry->page[MENU.cur];

                if (MENU.cur >= entry->count)
                    price = entry->price;
                else {
                    if (gallery_is_card_owned(&FLAGS, page->id)) {
                        MENU.step = LIST_OPEN_CARD;
                        MENU.card_id = page->id;
                        fade_start(SC_FADE_TO_BLACK, FADE_FRAMES);
                        sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, SC_SE_VOICE_DECIDE_1P);
                        break;
                    }
                    price = page->price;
                }
                if (MENU.ask == SC_WINDOW_FREE && price <= FLAGS.coins) {
                    Window *w = &WORK->window;
                    int current = MENU.cur;
                    int length1 = strlen(g_gallery_menu_texts[1][LANG]);
                    int length2 = strlen(g_gallery_menu_texts[2][LANG]);
                    int x, y;

                    w->w = (length1 > length2 ? length1 : length2) * 12 + 16;
                    /* Put the window under the card, kept inside the screen. */
                    x = current % CARDS_PER_ROW * CARD_STEP_X + 51 - w->w / 2.0f;
                    y = current / CARDS_PER_ROW;
                    y = y * CARD_STEP_Y + 116;
                    w->title = 0;
                    w->item_count = 2;
                    w->items = g_gallery_buy_menu_rows;
                    w->x = x - 4;
                    w->y = y;
                    w->h = -1.0f;
                    w->opened = 0;
                    w->draw = 0;
                    w->color = SC_COLOR_BLACK;
                    w->hidden = 0;
                    w->flags = 0;
                    if (w->x < SCREEN_LEFT)
                        w->x = SCREEN_LEFT;
                    else if (w->x + w->w > SCREEN_RIGHT)
                        w->x = SCREEN_RIGHT - w->w;
                    MENU.dialog = menu_window_open(w, 0, -2, 0);
                    MENU.ask = SC_WINDOW_OPENING;
                    MENU.answer = 0;
                    MENU.step = LIST_ASK;
                    _builtin_strcpy(WORK->line[28], g_gallery_menu_texts[1][LANG]);
                    _builtin_strcpy(WORK->line[27], g_gallery_menu_texts[2][LANG]);
                } else
                    sound_play_se(SC_SE_BANK_MENU, SC_SE_REFUSED, 0, SC_SE_VOICE_ANY);
                break;
            } else if (held & SC_PAD_CANCEL) {
                MENU.step = LIST_LEAVE;
                MENU.unk_48 = 1;
                MENU.leaving = MENU.unk_48;
                sound_play_se(SC_SE_BANK_MENU, SC_SE_CANCEL, 0, SC_SE_VOICE_ANY);
                fade_start(SC_FADE_TO_BLACK, FADE_FRAMES);
                break;
            }
        }
        {
            /* Move the cursor; every direction wraps round. */
            int pressed = WORK->pressed;

            if (pressed & SC_PAD_UP) {
                if ((MENU.cur -= CARDS_PER_ROW) < 0) {
                    while ((MENU.cur += CARDS_PER_ROW) < MENU.rows)
                        ;
                    MENU.cur -= CARDS_PER_ROW;
                }
                moved = 1;
            } else if (pressed & SC_PAD_DOWN) {
                if ((MENU.cur += CARDS_PER_ROW) >= MENU.rows) {
                    while ((MENU.cur -= CARDS_PER_ROW) >= 0)
                        ;
                    MENU.cur += CARDS_PER_ROW;
                }
                moved = 1;
            }
            if (pressed & SC_PAD_RIGHT) {
                if (++MENU.cur >= MENU.rows)
                    MENU.cur = 0;
                moved = 1;
            } else if (pressed & SC_PAD_LEFT) {
                if (--MENU.cur < 0)
                    MENU.cur = MENU.rows - 1;
                moved = 1;
            }
            if (moved)
                sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_1P, 0, SC_SE_VOICE_CURSOR_1P);
        }
        break;
    case LIST_ASK: {
        int held = WORK->held;

        if (MENU.ask == SC_WINDOW_ACTIVE) {
            if (held & SC_PAD_CANCEL) {
                menu_window_close(MENU.dialog);
                sound_play_se(SC_SE_BANK_MENU, SC_SE_CANCEL, 0, SC_SE_VOICE_ANY);
                MENU.step = LIST_CLOSE_WINDOW;
                break;
            }
            if (held & SC_PAD_DECIDE) {
                if (MENU.answer == 0) {
                    int done = 0;
                    int is_new;
                    int card_index;
                    Page *page;
                    Task *task;

                    /* This card at its own price... */
                    if (MENU.cur != entry->count) {
                        page = entry->page[MENU.cur];
                        gallery_set_card_owned(&FLAGS, page->id, 1);
                        done = mission_grant_rewards(page);
                        FLAGS.coins -= page->price;
                        WORK->seen[MENU.cur] = 1;
                        card_index = MENU.cur;
                        is_new = 0;
                    } else {
                        /* ...or a random one. One time in four, or when none is owned yet, it is sure to be new;
                         * otherwise it is one the player already has. */
                        int missing = rand() & 3;

                        if (missing == 0 || gallery_count_owned_in_set(entry) == 0) {
                            missing = entry->count - gallery_count_owned_in_set(entry);
                            missing = rand() % missing;
                            for (i = 0;; i++) {
                                if (0)
                                    g_scroll_plane_depth = i; /* SHC regalloc barrier */
                                if (!gallery_is_card_owned(&FLAGS, entry->page[i]->id)) {
                                    if (--missing < 0)
                                        break;
                                }
                            }
                            is_new = 0;
                            done = mission_grant_rewards(entry->page[i]);
                        } else {
                            missing = gallery_count_owned_in_set(entry);
                            missing = rand() % missing;
                            for (i = 0;; i++) {
                                if (gallery_is_card_owned(&FLAGS, entry->page[i]->id)) {
                                    if (--missing < 0)
                                        break;
                                }
                            }
                            is_new = 1;
                        }
                        page = entry->page[i];
                        WORK->seen[i] = 1;
                        gallery_set_card_owned(&FLAGS, page->id, 1);
                        FLAGS.coins -= entry->price;
                        card_index = i;
                    }
                    g_task_current = MENU.task;
                    task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, gallery_card_get_task,
                                       k_task_name_gallery_card_get);
                    if (task) {
                        Card *card = &task->card;

                        task->x = MENU.cur % CARDS_PER_ROW * CARD_STEP_X + CARD_LEFT;
                        task->y = MENU.cur / CARDS_PER_ROW * CARD_STEP_Y + CARD_TOP;
                        /* The card flies from the place of the cursor to its own. */
                        card->x = card_index % CARDS_PER_ROW * CARD_STEP_X + CARD_LEFT;
                        card->y = card_index / CARDS_PER_ROW * CARD_STEP_Y + CARD_TOP;
                        card->no = card_index;
                        card->is_new = is_new;
                    }
                    sprintf(WORK->line[30], g_gallery_card_bought_formats[LANG], page->id,
                            page->name[LANG]);
                    MENU.leaving = 0;
                    if (done == 0)
                        MENU.step = LIST_SHOW_CARD;
                    else
                        MENU.step = LIST_UNLOCKED;
                    MENU.purchased = 1;
                    sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, SC_SE_VOICE_DECIDE_1P);
                } else {
                    menu_window_close(MENU.dialog);
                    sound_play_se(SC_SE_BANK_MENU, SC_SE_CANCEL, 0, SC_SE_VOICE_ANY);
                    MENU.step = LIST_CLOSE_WINDOW;
                }
                break;
            }
            if (held & SC_PAD_UP) {
                Dialog *dialog = menu_window_get(MENU.dialog);
                dialog->choice = MENU.answer = 0;
            } else if (held & SC_PAD_DOWN) {
                Dialog *dialog = menu_window_get(MENU.dialog);
                dialog->choice = MENU.answer = 1;
            }
        }
        break;
    }
    case LIST_SHOW_CARD:
        if (MENU.leaving++ > EXIT_FRAMES && WORK->unk_D8220 == 0) {
            menu_window_close(MENU.dialog);
            MENU.leaving = 0;
            MENU.step = LIST_CLOSE_WINDOW;
        }
        break;
    case LIST_CLOSE_WINDOW:
        if (MENU.ask == SC_WINDOW_FREE)
            MENU.step = LIST_CHOOSE;
        break;
    case LIST_UNLOCKED:
        if (MENU.leaving++ == EXIT_FRAMES) {
            fade_start(SC_FADE_TO_BLACK, EXIT_FADE_FRAMES);
            midi_fade_out(BGM_FADE_FRAMES);
            menu_window_close(MENU.dialog);
        } else if (MENU.leaving > EXIT_FRAMES + EXIT_FADE_FRAMES)
            MENU.state = SC_GALLERY_UNLOCK_MESSAGE;
        break;
    }
    /* The cursor moved: write the caption (name, or price) again. */
    if (MENU.refresh) {
        MENU.refresh = 0;
        moved = 1;
    }
    if (moved) {
        char buffer[128];
        Page *page = entry->page[MENU.cur];

        if (MENU.cur == entry->count)
            ;
        else {
            if (!gallery_is_card_owned(&FLAGS, page->id)) {
                if (FLAGS.coins >= page->price)
                    sprintf(buffer, g_gallery_card_available_formats[LANG], page->id, page->price);
                else
                    sprintf(buffer, g_gallery_card_too_expensive_formats[LANG], page->id,
                            page->price);
            } else
                sprintf(buffer, k_fmt_card_number_and_name, page->id, *page->name);
        }
        _builtin_strcpy(WORK->line[30], buffer);
    }
    text_printf(k_fmt_card_caption_setup, 20.0f, 380.0f, 600.0f, SC_COLOR_WHITE);
    text_printf(WORK->line[30]);
    menu_draw_bevel_box(12.0f, 372.0f, 616.0f, 34.0f, 500.0f, 0xc0008080);
    /* The thumbnails. A card bought on this visit pulses, the chosen one is framed. */
    for (i = 0; i < MENU.rows; i++) {
        int x = i % CARDS_PER_ROW * CARD_STEP_X + CARD_LEFT;
        int y = i / CARDS_PER_ROW * CARD_STEP_Y + CARD_TOP;
        unsigned color;
        unsigned level;
        float center_x, center_y;

        if (MENU.cur == i) {
            color = SC_COLOR_YELLOW;
            level = SC_COLOR_MAX;
            menu_draw_bevel_box(x - 4, y - 4, CARD_FRAME_WIDTH, CARD_FRAME_HEIGHT, 400.0f, 0);
        } else if (WORK->seen[i]) {
            int length1;

            color = SC_COLOR_WHITE;
            length1 = (unsigned char)(g_system.blink << 3);
            if (length1 & 128)
                length1 = 255 - length1;
            level = length1 + LEVEL_NORMAL;
        } else {
            color = SC_COLOR_WHITE;
            level = LEVEL_NORMAL;
        }
        center_x = x + 32;
        center_y = y + 52;
        if (i == entry->count) {
            if (i != MENU.cur)
                gallery_draw_card_thumbnail(x, y, -1, level, 200.0f, 1.0f);
            else {
                gallery_draw_card_thumbnail(x, y, (unsigned)MENU.timer / 2 % entry->count, 128,
                                            200.0f, 1.0f);
                text_printf_centered(center_x, y + 7, k_fmt_card_list_unknown,
                                     (int)level << 16 | (int)level << 8 | (int)level |
                                         SC_COLOR_OPAQUE);
            }
            text_printf_centered(center_x, center_y, k_fmt_card_number_unknown, 600.0f, color);
        } else if (gallery_is_card_owned(&FLAGS, entry->page[i]->id)) {
            gallery_draw_card_thumbnail(x, y, i, level, 200.0f, 1.0f);
            text_printf_centered(center_x, center_y, k_fmt_card_number, 600.0f, color,
                                 entry->page[i]->id);
        } else {
            gallery_draw_card_thumbnail(x, y, -1, level, 200.0f, 1.0f);
            text_printf_centered(center_x, center_y, k_fmt_card_number, 600.0f, color,
                                 entry->page[i]->id);
            if (MENU.cur == i) {
                unsigned price_color;

                if (0)
                    y = level; /* SHC regalloc barrier */
                price_color = FLAGS.coins >= entry->page[i]->price ? SC_COLOR_CYAN : TOO_DEAR_COLOR;
                if (0)
                    price_color = x + y; /* SHC regalloc barrier */
                menu_draw_bevel_box(x - 4, y - 4, CARD_FRAME_WIDTH, CARD_FRAME_HEIGHT, 700.0f,
                                    SC_COLOR_BLACK);
                text_printf_centered(center_x, y + 8, k_fmt_card_price, 800.0f, price_color,
                                     entry->page[i]->price);
                text_printf_centered(center_x, (y + 8) + 21.0f, k_fmt_card_price_unit, 800.0f,
                                     price_color);
            }
        }
    }
    gallery_draw_points();
    gallery_draw_card_count(gallery_count_owned_in_set(entry), entry->count, 2);
    g_scroll_plane_color = BACKGROUND_DARK;
    scroll_draw();
    /* The two answers of the window. */
    if (MENU.ask) {
        Result result;

        result = menu_window_update(MENU.dialog, 700.0f);
        MENU.ask = result.state;
        if (0)
            text_printf_centered(0.0f, 0.0f, 0); /* SHC regalloc barrier */
        if (MENU.ask == SC_WINDOW_ACTIVE) {
            Window *w = &WORK->window;
            float x, y, text_y;

            text_set_font(DIALOG_FONT);
            text_set_proportional(0);
            text_set_depth(800.0f);
            x = w->x + w->w / 2.0f;
            y = w->y + 12.0f;
            text_y = y + 19.0f;
            if (MENU.answer == 0) {
                if (!(MENU.leaving & 4)) {
                    text_set_color(SC_COLOR_YELLOW);
                } else {
                    text_set_color(0xffe80000);
                }
                text_printf_centered(x, y, WORK->line[28]);
                text_set_color(CHOICE_COLOR_OFF);
                text_printf_centered(x, text_y, WORK->line[27]);
            } else {
                text_set_color(CHOICE_COLOR_OFF);
                text_printf_centered(x, y, WORK->line[28]);
                text_set_color(SC_COLOR_YELLOW);
                text_printf_centered(x, text_y, WORK->line[27]);
            }
        }
    }
}
