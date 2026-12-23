/* @unit 8c054ca0-8c055e20 -round=zero -speed */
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
typedef struct { int count; int unk_4; int background; Entry *entry[1]; } Album;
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
typedef struct { int unk_00; int coins; } Flags;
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
typedef struct { char pad_000000[0x2C8000]; char work[1]; } Net;
typedef struct { int state; int unk_04; } Result;
typedef struct { int unk_00; int unk_04; unsigned choice; } Dialog;
typedef struct { float unk_00; float x, y; int no; int is_new; } Card;
typedef struct { char pad_00[0x20]; float x, y; char pad_28[0x18]; Card card; } Task;

extern Menu g_mode_work;
extern Net *g_work_ram;
extern Flags g_mission_save;
typedef struct { char pad_00[0xAC]; char blink; char pad_B0[0xEC - 0xAD]; int lang; } System;
extern System g_system;
extern int g_task_current;
extern short g_scroll_plane;
extern float g_scroll_plane_depth;
extern unsigned g_scroll_plane_color;
extern char *g_gallery_menu_texts[][4];
extern int g_gallery_buy_menu_rows[];
extern char *g_gallery_card_bought_formats[], *g_gallery_card_available_formats[], *g_gallery_card_too_expensive_formats[];
extern char k_task_name_gallery_card_get[], k_fmt_card_number_and_name[], k_fmt_card_caption_setup[], k_fmt_card_list_unknown[], k_fmt_card_number_unknown[];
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

void gallery_state_card_list(void)
{
    Entry *entry = MENU.entry;
    int moved = 0;
    int i;

    if (MENU.timer == 0) {
        if (MENU.reload_background && MENU.album->background) {
            texture_set_page(0);
            g_scroll_plane = 0;
            scroll_load_texture(640, 480, 0x903, 0, BASE);
            scroll_fit_image(640, 480, 0);
            g_scroll_plane_depth = 100.0f;
            MENU.reload_background = 0;
        }
        MENU.rows = entry->count;
        MENU.step = 0;
        fade_start(5, 48);
        WORK->unk_D8220 = 0;
    }
    text_set_color(0xffe8e8e8);
    text_set_font(4);
    text_set_depth(600.0f);
    text_set_proportional(1);
    text_printf_centered(320.0f, 32.0f, WORK->line[29]);
    text_set_proportional(0);
    switch (MENU.step) {
    case 4:
        if (MENU.count++ > 48)
            MENU.state = 1;
        break;
    case 5:
        if (MENU.count++ > 48) {
            if (MENU.card_id == 0) {
                gallery_upload_current_picture();
                MENU.state = 3;
                if (0) MENU.ask = 0; /* dead reference: orders the registers */
                fade_start(5, 48);
            } else
                MENU.unk_4C = 1;
        }
        break;
    case 0:
        if (MENU.timer > 48) {
            int held = WORK->held;

            if (held & 0x240) {
                int price;
                Page *page = entry->page[MENU.cur];

                if (MENU.cur >= entry->count)
                    price = entry->price;
                else {
                    if (gallery_is_card_owned(&FLAGS, page->id)) {
                        MENU.step = 5;
                        MENU.card_id = page->id;
                        fade_start(6, 48);
                        sound_play_se(3, 37, 0, 5);
                        break;
                    }
                    price = page->price;
                }
                if (MENU.ask == 0 && price <= FLAGS.coins) {
                    Window *w = &WORK->window;
                    int cur = MENU.cur;
                    int a = strlen(g_gallery_menu_texts[1][LANG]);
                    int b = strlen(g_gallery_menu_texts[2][LANG]);
                    int x, y;

                    w->w = (a > b ? a : b) * 12 + 16;
                    x = cur % 8 * 78 + 51 - w->w / 2.0f;
                    y = cur / 8;
                    y = y * 76 + 116;
                    w->title = 0;
                    w->item_count = 2;
                    w->items = g_gallery_buy_menu_rows;
                    w->x = x - 4;
                    w->y = y;
                    w->h = -1.0f;
                    w->opened = 0;
                    w->draw = 0;
                    w->color = 0xff000000;
                    w->hidden = 0;
                    w->flags = 0;
                    if (w->x < 8.0f)
                        w->x = 8.0f;
                    else if (w->x + w->w > 632.0f)
                        w->x = 632.0f - w->w;
                    MENU.dialog = menu_window_open(w, 0, -2, 0);
                    MENU.ask = 1;
                    MENU.answer = 0;
                    MENU.step = 1;
                    _builtin_strcpy(WORK->line[28], g_gallery_menu_texts[1][LANG]);
                    _builtin_strcpy(WORK->line[27], g_gallery_menu_texts[2][LANG]);
                } else
                    sound_play_se(3, 50, 0, -1);
                break;
            } else if (held & 0x20) {
                MENU.step = 4;
                MENU.unk_48 = 1;
                MENU.leaving = MENU.unk_48;
                sound_play_se(3, 49, 0, -1);
                fade_start(6, 48);
                break;
            }
        }
        {
            int pressed = WORK->pressed;

            if (pressed & 0x2000) {
                if ((MENU.cur -= 8) < 0) {
                    while ((MENU.cur += 8) < MENU.rows)
                        ;
                    MENU.cur -= 8;
                }
                moved = 1;
            } else if (pressed & 0x1000) {
                if ((MENU.cur += 8) >= MENU.rows) {
                    while ((MENU.cur -= 8) >= 0)
                        ;
                    MENU.cur += 8;
                }
                moved = 1;
            }
            if (pressed & 0x400) {
                if (++MENU.cur >= MENU.rows)
                    MENU.cur = 0;
                moved = 1;
            } else if (pressed & 0x800) {
                if (--MENU.cur < 0)
                    MENU.cur = MENU.rows - 1;
                moved = 1;
            }
            if (moved)
                sound_play_se(3, 35, 0, 3);
        }
        break;
    case 1: {
        int held = WORK->held;

        if (MENU.ask == 2) {
            if (held & 0x20) {
                menu_window_close(MENU.dialog);
                sound_play_se(3, 49, 0, -1);
                MENU.step = 3;
                break;
            }
            if (held & 0x240) {
                if (MENU.answer == 0) {
                    int done = 0;
                    int is_new;
                    int no;
                    Page *page;
                    Task *task;

                    if (MENU.cur != entry->count) {
                        page = entry->page[MENU.cur];
                        gallery_set_card_owned(&FLAGS, page->id, 1);
                        done = mission_grant_rewards(page);
                        FLAGS.coins -= page->price;
                        WORK->seen[MENU.cur] = 1;
                        no = MENU.cur;
                        is_new = 0;
                    } else {
                        int n = rand() & 3;

                        if (n == 0 || gallery_count_owned_in_set(entry) == 0) {
                            n = entry->count - gallery_count_owned_in_set(entry);
                            n = rand() % n;
                            for (i = 0;; i++) {
                                if (0) g_scroll_plane_depth = i; /* dead reference: orders the registers */
                                if (!gallery_is_card_owned(&FLAGS, entry->page[i]->id)) {
                                    if (--n < 0)
                                        break;
                                }
                            }
                            is_new = 0;
                            done = mission_grant_rewards(entry->page[i]);
                        } else {
                            n = gallery_count_owned_in_set(entry);
                            n = rand() % n;
                            for (i = 0;; i++) {
                                if (gallery_is_card_owned(&FLAGS, entry->page[i]->id)) {
                                    if (--n < 0)
                                        break;
                                }
                            }
                            is_new = 1;
                        }
                        page = entry->page[i];
                        WORK->seen[i] = 1;
                        gallery_set_card_owned(&FLAGS, page->id, 1);
                        FLAGS.coins -= entry->price;
                        no = i;
                    }
                    g_task_current = MENU.task;
                    task = task_create(8, 1, gallery_card_get_task, k_task_name_gallery_card_get);
                    if (task) {
                        Card *card = &task->card;

                        task->x = MENU.cur % 8 * 78 + 15;
                        task->y = MENU.cur / 8 * 76 + 64;
                        card->x = no % 8 * 78 + 15;
                        card->y = no / 8 * 76 + 64;
                        card->no = no;
                        card->is_new = is_new;
                    }
                    sprintf(WORK->line[30], g_gallery_card_bought_formats[LANG], page->id, page->name[LANG]);
                    MENU.leaving = 0;
                    if (done == 0)
                        MENU.step = 2;
                    else
                        MENU.step = 6;
                    MENU.purchased = 1;
                    sound_play_se(3, 37, 0, 5);
                } else {
                    menu_window_close(MENU.dialog);
                    sound_play_se(3, 49, 0, -1);
                    MENU.step = 3;
                }
                break;
            }
            if (held & 0x2000) {
                Dialog *d = menu_window_get(MENU.dialog);
                d->choice = MENU.answer = 0;
            } else if (held & 0x1000) {
                Dialog *d = menu_window_get(MENU.dialog);
                d->choice = MENU.answer = 1;
            }
        }
        break;
    }
    case 2:
        if (MENU.leaving++ > 30 && WORK->unk_D8220 == 0) {
            menu_window_close(MENU.dialog);
            MENU.leaving = 0;
            MENU.step = 3;
        }
        break;
    case 3:
        if (MENU.ask == 0)
            MENU.step = 0;
        break;
    case 6:
        if (MENU.leaving++ == 30) {
            fade_start(6, 16);
            midi_fade_out(256);
            menu_window_close(MENU.dialog);
        } else if (MENU.leaving > 46)
            MENU.state = 4;
        break;
    }
    if (MENU.refresh) {
        MENU.refresh = 0;
        moved = 1;
    }
    if (moved) {
        char buf[128];
        Page *page = entry->page[MENU.cur];

        if (MENU.cur == entry->count)
            ;
        else {
            if (!gallery_is_card_owned(&FLAGS, page->id)) {
                if (FLAGS.coins >= page->price)
                    sprintf(buf, g_gallery_card_available_formats[LANG], page->id, page->price);
                else
                    sprintf(buf, g_gallery_card_too_expensive_formats[LANG], page->id, page->price);
            } else
                sprintf(buf, k_fmt_card_number_and_name, page->id, *page->name);
        }
        _builtin_strcpy(WORK->line[30], buf);
    }
    text_printf(k_fmt_card_caption_setup, 20.0f, 380.0f, 600.0f, 0xffe8e8e8);
    text_printf(WORK->line[30]);
    menu_draw_bevel_box(12.0f, 372.0f, 616.0f, 34.0f, 500.0f, 0xc0008080);
    for (i = 0; i < MENU.rows; i++) {
        int x = i % 8 * 78 + 15;
        int y = i / 8 * 76 + 64;
        unsigned color;
        unsigned level;
        float fx, fy;

        if (MENU.cur == i) {
            color = 0xffe8e800;
            level = 255;
            menu_draw_bevel_box(x - 4, y - 4, 72.0f, 56.0f, 400.0f, 0);
        } else if (WORK->seen[i]) {
            int a;

            color = 0xffe8e8e8;
            a = (unsigned char)(g_system.blink << 3);
            if (a & 128)
                a = 255 - a;
            level = a + 128;
        } else {
            color = 0xffe8e8e8;
            level = 128;
        }
        fx = x + 32;
        fy = y + 52;
        if (i == entry->count) {
            if (i != MENU.cur)
                gallery_draw_card_thumbnail(x, y, -1, level, 200.0f, 1.0f);
            else {
                gallery_draw_card_thumbnail(x, y, (unsigned)MENU.timer / 2 % entry->count, 128, 200.0f, 1.0f);
                text_printf_centered(fx, y + 7, k_fmt_card_list_unknown, (int)level << 16 | (int)level << 8 | (int)level | 0xff000000);
            }
            text_printf_centered(fx, fy, k_fmt_card_number_unknown, 600.0f, color);
        } else if (gallery_is_card_owned(&FLAGS, entry->page[i]->id)) {
            gallery_draw_card_thumbnail(x, y, i, level, 200.0f, 1.0f);
            text_printf_centered(fx, fy, k_fmt_card_number, 600.0f, color, entry->page[i]->id);
        } else {
            gallery_draw_card_thumbnail(x, y, -1, level, 200.0f, 1.0f);
            text_printf_centered(fx, fy, k_fmt_card_number, 600.0f, color, entry->page[i]->id);
            if (MENU.cur == i) {
                unsigned rgb;

                if (0) y = level; /* dead reference: orders the registers */
                rgb = FLAGS.coins >= entry->page[i]->price ? 0xff00e8e8 : 0xffe80000;
                if (0) rgb = x + y; /* dead reference: orders the registers */
                menu_draw_bevel_box(x - 4, y - 4, 72.0f, 56.0f, 700.0f, 0xff000000);
                text_printf_centered(fx, y + 8, k_fmt_card_price, 800.0f, rgb, entry->page[i]->price);
                text_printf_centered(fx, (y + 8) + 21.0f, k_fmt_card_price_unit, 800.0f, rgb);
            }
        }
    }
    gallery_draw_points();
    gallery_draw_card_count(gallery_count_owned_in_set(entry), entry->count, 2);
    g_scroll_plane_color = 0xff606060;
    scroll_draw();
    if (MENU.ask) {
        Result r;

        r = menu_window_update(MENU.dialog, 700.0f);
        MENU.ask = r.state;
        if (0) text_printf_centered(0.0f, 0.0f, 0); /* dead reference: orders the registers */
        if (MENU.ask == 2) {
            Window *w = &WORK->window;
            float x, y, y2;

            text_set_font(4);
            text_set_proportional(0);
            text_set_depth(800.0f);
            x = w->x + w->w / 2.0f;
            y = w->y + 12.0f;
            y2 = y + 19.0f;
if (MENU.answer == 0) {
if (!(MENU.leaving & 4)) {
text_set_color(0xffe8e800);
} else {
text_set_color(0xffe80000);
}
text_printf_centered(x, y, WORK->line[28]);
text_set_color(0xff8b8b8b);
text_printf_centered(x, y2, WORK->line[27]);
} else {
text_set_color(0xff8b8b8b);
text_printf_centered(x, y, WORK->line[28]);
text_set_color(0xffe8e800);
text_printf_centered(x, y2, WORK->line[27]);
}
        }
    }
}
