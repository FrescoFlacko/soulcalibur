/* @unit 8c054000-8c054ca0 -round=zero -speed */
typedef struct {
    short count;
    char is_slideshow;
    char is_collection_data;
    int unk_4;
    char name[4][64];
    int *image[1];
} Entry;
typedef struct { int count; int unk_4; int background; Entry *entry[1]; } Album;
typedef struct {
    int state;
    int timer;
    char pad_08[8];
    int purchased;
    int count;
    unsigned leaving;
    char pad_1C[8];
    Album *album;
    char pad_28[4];
    int from_mission;
    int total_cards;
    int task;
    int card_id;
    char pad_3C[4];
    int reload_background;
    int unk_44;
    char pad_48[8];
    int background_loaded;
    int owned_cards;
    int cur;
    int top;
    int category_count;
    int first_line;
    int card_cursor;
    Entry *entry;
    int refresh;
    int texture[36];
    int picture_lines;
} Menu;
typedef struct { char pad_00[16]; short unk_10, unk_12, unk_14, unk_16; } Flags;
typedef struct {
    char pad_00000[0x96000];
    char image[33][0x2000];
    char pad_D8000[0x100];
    int slot[6];
    char seen[0xF4];
    int unk_D820C;
    int held;
    int pressed;
    int repeat;
    char pad_D821C[0x83C];
    int order_index;
    int unk_D8A5C;
    short order[0x3EC];
    char line[32][128];
} Work;
typedef struct { char pad_000000[0x2C8000]; char work[1]; } Net;

extern Menu g_mode_work;
extern Net *g_work_ram;
extern Flags g_mission_save;
extern int g_system_tick;
extern int g_system_language;
extern int g_task_current;
extern short g_scroll_plane;
extern float g_scroll_plane_depth;
extern unsigned g_scroll_plane_color;
extern char *g_gallery_menu_texts[];
extern char k_fmt_art_gallery_title[], k_task_name_gallery_scroll_arrows[], k_fmt_gallery_page_number[];
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void text_printf(char *fmt, ...);
extern int gallery_is_category_open(Flags *, int);
extern int gallery_count_owned_in_set(Entry *);
extern void gallery_set_category_open(Flags *, int, int);
extern int gallery_is_card_owned(Flags *, int);
extern int character_is_unlocked(int);
extern void gallery_format_category_list(Album *, int, int);
extern void texture_set_page(int);
extern int scroll_load_texture(int, int, int, unsigned, char *);
extern void scroll_fit_image(int, int, int);
extern void fade_start(int, int);
extern int task_create(int, int, void (*)(void), char *);
extern void gallery_scroll_arrows_task(void);
extern void sound_play_se(int, int, int, int);
extern void srand(int);
extern int rand(void);
extern void midi_fade_out(int);
extern void mission_request_data_load(void);
extern void texture_reset_human_page(void);
extern void memory_clear_words(char *, int);
extern void jpeg_open(int *, int, int *);
extern void jpeg_decode_image(char *);
extern void midi_stop_songs(void);
extern void menu_prepare_title(void);
extern void mode_change(int);
extern void mode_return_to_scene(int);
extern float math_sin_angle16(int);
extern void menu_draw_bevel_box(float x, float y, float w, float h, float z, unsigned color);
extern int strlen(char *);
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

void gallery_state_category_list(void)
{
    int first;
    unsigned buttons;
    Album *album = MENU.album;
    int i;
    int color;
    int y;
    int top;
    int x, w;

    text_printf_centered(320.0f, 32.0f, k_fmt_art_gallery_title);
    if (MENU.timer == 0) {
        int total = 0;

        if (!gallery_is_category_open(&g_mission_save, album->count - 3)) {
            int differs = 0;
            for (i = 0; i < album->count - 3;) {
                if (gallery_count_owned_in_set(album->entry[i]) != album->entry[i]->count)
                    differs = 1;
                i++;
                if (!differs)
                    continue;
                break;
            }
            if (!differs) {
                gallery_set_category_open(&g_mission_save, album->count - 3, 1);
                gallery_set_category_open(&g_mission_save, album->count - 2, 1);
            }
        }
        gallery_set_category_open(&g_mission_save, album->count - 1, 0);
        if (g_mission_save.unk_10 > 0 || g_mission_save.unk_12 > 0 || g_mission_save.unk_14 > 0
            || g_mission_save.unk_16 > 0 || character_is_unlocked(9) || character_is_unlocked(19))
            gallery_set_category_open(&g_mission_save, album->count - 1, 1);
        _builtin_strcpy(WORK->line[30], (char *)*(int *)&g_gallery_menu_texts[g_system_language - 1]);
        gallery_format_category_list(album, MENU.top, MENU.first_line);
        if (MENU.reload_background && album->background) {
            texture_set_page(0);
            g_scroll_plane = 0;
            scroll_load_texture(640, 480, 0x903, 0, BASE);
            scroll_fit_image(640, 480, 0);
            g_scroll_plane_depth = 100.0f;
            MENU.reload_background = 0;
            MENU.background_loaded = 1;
        } else if (album->background == 0)
            MENU.background_loaded = 0;
        fade_start(5, 48);
        if (WORK->unk_D820C) {
            g_task_current = MENU.task;
            task_create(8, 1, gallery_scroll_arrows_task, k_task_name_gallery_scroll_arrows);
        }
        WORK->unk_D820C = 1;
        for (i = 0; i < 17; i++) {
            if (gallery_is_category_open(&g_mission_save, i))
                total = total + gallery_count_owned_in_set(album->entry[i]);
        }
        MENU.owned_cards = total;
    }
    if (MENU.count == 0) {
        int repeat;

        if (MENU.timer > 48) {
            int pressed = WORK->pressed;

            if (pressed & 0x240) {
                MENU.count = 1;
                MENU.entry = album->entry[WORK->slot[MENU.cur]];
                sound_play_se(3, 37, 0, 5);
                if (MENU.entry->is_slideshow) {
                    int n;
                    int id;
                    int pick;

                    srand(g_system_tick);
                    n = 0;
                    for (id = 1; id <= MENU.total_cards; id++) {
                        if (gallery_is_card_owned(&g_mission_save, id))
                            { WORK->order[n] = id; n++; }
                    }
                    WORK->order[n] = -1;
                    WORK->order_index = pick = rand() % n;
                    if (pressed & 0x200) {
                        for (id = 0; id < n; id++) {
                            pick = rand() % n;
                            if (pick != id) {
                                short swap = WORK->order[pick];
                                WORK->order[pick] = WORK->order[id];
                                WORK->order[id] = swap;
                            }
                            pick = 0;
                            WORK->order_index = 0;
                        }
                    }
                    MENU.card_id = WORK->order[pick];
                    midi_fade_out(0x300);
                } else if (MENU.entry->is_collection_data) {
                }
                fade_start(6, 48);
            } else if (pressed & 0x20) {
                MENU.count = MENU.leaving = 1;
                if (MENU.from_mission)
                    mission_request_data_load();
                midi_fade_out(0x300);
                sound_play_se(3, 49, 0, -1);
                fade_start(6, 48);
            }
        }
        buttons = WORK->repeat;
        repeat = buttons;
        if (repeat & 0x2000) {
            int old = MENU.cur;

            if (--MENU.cur < 0) {
                MENU.cur = 4;
                while (MENU.cur + MENU.top >= MENU.category_count)
                    MENU.cur--;
            }
            if (old != MENU.cur)
                sound_play_se(3, 35, 0, 3);
        } else if (repeat & 0x1000) {
            int old = MENU.cur;

            if (++MENU.cur >= 5)
                MENU.cur = 0;
            if (MENU.cur + MENU.top >= MENU.category_count)
                MENU.cur = 0;
            if (old != MENU.cur)
                sound_play_se(3, 35, 0, 3);
        } else {
            int pressed = WORK->pressed;

            if (pressed & 0x488) {
                if ((MENU.top += 5) >= MENU.category_count)
                    MENU.top -= 5;
                else {
                scroll:
                    gallery_format_category_list(album, MENU.top, MENU.first_line);
                    if (MENU.top + MENU.cur >= MENU.category_count)
                        MENU.cur = MENU.category_count - MENU.top - 1;
                    sound_play_se(3, 35, 0, 3);
                }
            } else if (pressed & 0x814) {
                if ((MENU.top -= 5) < 0)
                    MENU.top += 5;
                else
                    goto scroll;
            }
        }
    } else {
        int n = MENU.count++;
        Entry *entry = MENU.entry;

        if (!MENU.leaving) {
            if (n > 48) {
                if (entry->is_slideshow == 0 && entry->is_collection_data == 0) {
                    texture_reset_human_page();
                    g_scroll_plane = 80;
                    for (i = 0; i < entry->count; i++)
                        MENU.texture[i] = (unsigned short)scroll_load_texture(64, 48, 0x903, 0x80000000, WORK->image[i]);
                    MENU.state = 2;
                    MENU.card_cursor = 0;
                    MENU.picture_lines = 112;
                    MENU.unk_44 = 0;
                    MENU.refresh = 1;
                    memory_clear_words(WORK->seen, 128);
                    _builtin_strcpy(WORK->line[29], entry->name[g_system_language - 1]);
                } else {
                    MENU.picture_lines = 112;
                    if (entry->is_slideshow != 0)
                        MENU.state = 5;
                    else
                        MENU.state = 6;
                }
            } else {
                int buf[7];

                n--;
                if (entry->count > n) {
                    jpeg_open(entry->image[n] + 54, 0x40000, buf);
                    jpeg_decode_image(WORK->image[n]);
                }
            }
        } else {
            if (n > 48) {
                midi_stop_songs();
                if (!MENU.from_mission) {
                    if (!MENU.purchased) {
                        menu_prepare_title();
                        mode_change(8);
                    } else
                        mode_return_to_scene(8);
                    fade_start(5, 30);
                } else
                    mode_change(62);
                return;
            }
        }
    }
    first = MENU.first_line;
    top = first;
    for (i = 0; i < 5; i++) {
        if (WORK->slot[i] < 0)
            break;
        y = i * 54;
        if (MENU.cur == i) {
            if (MENU.leaving == 0) {
                if (!(MENU.count & 4))
                    color = 0xffe8e800;
                else
                    color = 0xffe80000;
            } else
                color = 0xffe8e800;
            {
                unsigned a = 64.0f + math_sin_angle16(g_system_tick * 0xA0000 / 360) * 64.0f;
                a <<= 24;
                a = a | 0x808000;
                menu_draw_bevel_box(96.0f, y + 92, 448.0f, 52.0f, 400.0f, a);
            }
        } else
            color = 0xffe8e8e8;
        text_printf(WORK->line[top + i], 104.0f, y + 100.0f, 600.0f, color, 104.0f, 452.0f);
    }
    w = strlen(g_gallery_menu_texts[g_system_language - 1]) * 12;
    x = (640 - w) / 2;
    text_set_font(4);
    text_set_depth(600.0f);
    text_set_color(0xffe8e8e8);
    text_set_proportional(0);
    text_printf_centered(320.0f, 380.0f, WORK->line[30]);
    menu_draw_bevel_box(x - 8, 372.0f, w + 16, 34.0f, 500.0f, 0xc0008080);
    gallery_draw_points();
    gallery_draw_card_count(MENU.owned_cards, MENU.total_cards, 3);
    text_printf(k_fmt_gallery_page_number, 0xffe8e8e8, 600.0f, MENU.top / 5 + 1, (MENU.category_count - 1) / 5 + 1);
    if (MENU.background_loaded) {
        g_scroll_plane_color = 0xff606060;
        scroll_draw();
    }
}
