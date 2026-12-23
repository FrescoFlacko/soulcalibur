/* @unit 8c05af60-8c05c1e0 -round=zero -speed */
typedef struct { int unk_00[88]; } Stage;
typedef struct {
    int cost;
    short icon;
    char points;
    char **title;                       /* 0x08 */
    char **text;
    char **name;                        /* 0x10 */
    int stage_setup[54];
    int flags;                          /* 0xEC */
} Mission;
#define FLAGS(m) ((m)->flags & 0x1fffffff)
typedef struct { short notice_page; char pad_02[8]; char count, extra; short id[1]; } Page;
typedef struct { char pad_00[6]; short count; char pad_08[40]; Page *page[20]; Mission *mission[1]; } Book;
typedef struct {
    int state;
    int timer;
    char pad_08[0xC];
    int count;
    char pad_18[8];
    char *heap;                         /* 0x20 */
    int unk_24;
    Book *book;                         /* 0x28 */
    char pad_2C[0xC];
    int page;                           /* 0x38 */
    char pad_3C[0xC];
    unsigned unk_48; int unk_4C, unk_50;
    int slide;                          /* 0x54 */
} Menu;
typedef struct {
    int title;
    int item_count;
    int items;
    float x, y, w, h;
    int opened;
    int draw;
    int centered;
    unsigned color;
    int unk_2C;
    int flags;
    int hidden;
} Box;
typedef struct { int handle, state, unk_08; Box box; } Window;
typedef struct { char pad_00[0x38]; int points; unsigned best; } Score;
typedef struct {
    int unk_00[3];
    int unk_0C;
    Window window[3];                   /* 0x10 */
    char pad_DC[0x48];
    char *line[128];                    /* 0x124 */
    int kind[128];                      /* 0x324 */
    int lines;                          /* 0x524 */
    float scroll;
    float speed;
    int ready;                          /* 0x530 */
    int cur;
    int shown;
    int unk_53C, unk_540;
    int task;                           /* 0x544 */
    Score *score;
    char pad_54C[0x4100];
    char *image[1];                     /* 0x464C */
} Work;
typedef struct { char pad_000000[0x2C8000]; char work[1]; } Net;
typedef struct { char pad_00[0xEC]; int lang; } System;
typedef struct { unsigned short held, pressed; } Pad;

extern volatile char k_task_name_mission_stage_picture;
extern volatile char k_task_name_mission_points_display;
extern volatile char k_fmt_mission_description_line;
extern volatile char k_fmt_mission_description_line_more;
extern volatile char k_fmt_mission_title_measure;
extern volatile char k_fmt_mission_title;
extern volatile char k_fmt_mission_start_prompt;
extern volatile char k_fmt_mission_select_up_arrow;
extern volatile char k_fmt_mission_select_down_arrow;
extern Menu g_mode_work;
extern int g_mission_page_slide;
extern Net *g_work_ram;
extern System g_system;
extern Pad *g_match_pads[2];
extern Stage g_mission_stage_setup;
extern char g_mission_title_text[], g_mission_save[];
extern struct { unsigned short plays[200]; } g_mission_play_counts;
extern unsigned short g_mission_win_counts[];
extern struct { int points; } g_mission_notice_prize;
extern volatile int g_mission_notice_bonus;
extern char g_mission_notice_id;
extern volatile char g_mission_notice_is_last;
extern short g_mission_notice_page;
extern volatile short g_mission_notice_number;
extern short g_scroll_plane;
extern int g_vertex_buffer_desc[];
extern int g_task_current;
extern char g_text_alpha_mode;
extern char *g_stage_preview_data[], *g_mission_press_start_texts[];
extern struct { float x; } k_mission_select_box_x;
extern float k_mission_select_box_y;

extern void mission_stage_picture_task(void), mission_points_display_task(void);
extern int task_create(int, int, void (*)(void), char *);
extern void jpeg_decode(char *from, int size, char *to, int *out);
extern void texture_set_page(int);
extern void scroll_load_texture(int, int, int, int, char *);
extern int text_wrap_lines(char *, char **, int, int);
extern void mission_text_parse_line_colors(char **, int *, int);
extern void mission_text_remap_buttons(char *);
extern int menu_window_open(Box *, int, int, Pad *);
extern void menu_window_close(int);
extern float math_floor(float);
extern char *strcpy(char *, char *);
extern int mission_is_unlocked(char *, int);
extern void sound_play_se(int, int, int, int);
extern void mission_draw_icon(float, float, float, float, float, int, int, int, unsigned, int);
extern void kmSetUserClipping(int *, int, int, int, int, int);
extern void text_set_proportional(int);
extern void text_set_color(unsigned);
extern void text_set_depth(float);
extern char *text_copy_line(char *, char *);
extern int sprintf(char *, char *, ...);
extern void text_printf(char *, ...);
extern float text_measure(char *, ...);

#define MENU g_mode_work
#define WORK ((Work *)(g_work_ram->work + 0x262000))
#define LANG (g_system.lang - 1)

void mission_state_select_mission(void)
{
    int out[7];
    char text[228];
    char buf[256];
    Book *book = MENU.book;
    Page *page = book->page[MENU.page];
    Window *win = &WORK->window[1];
    Mission *mission;
    int id;
    int i, j;
    float speed;
    float x, y;

    if (!MENU.timer) {
        Box *box = &win->box;

        box->title = 0;
        box->item_count = 0;
        box->items = 0;
        box->x = k_mission_select_box_x.x;
        box->y = k_mission_select_box_y;
        box->w = 524.0f;
        box->h = 277.0f;
        box->opened = 0;
        box->draw = 0;
        box->centered = 1;
        box->color = 0xd0202060;
        box->flags = 1;
        box->hidden = 0;
        g_task_current = WORK->task;
        task_create(8, 1, mission_stage_picture_task, (char *)&k_task_name_mission_stage_picture);
        g_task_current = WORK->task;
        WORK->score = (Score *)task_create(8, 1, mission_points_display_task, (char *)&k_task_name_mission_points_display);
        MENU.slide = 0;
        MENU.count = -1;
    }
    if (0) MENU.slide = 0; /* dead reference: orders the registers */
    i = WORK->cur;
    mission = book->mission[id = page->id[i]];
    if (i != WORK->shown && g_mission_page_slide < 0) {
        WORK->shown = i;
        if (!WORK->image[mission->icon]) {
            char *heap = MENU.heap;

            WORK->unk_0C = 1;
            jpeg_decode(g_stage_preview_data[mission->icon], 0x80000, heap, out);
            if (out[0]) {
                WORK->image[mission->icon] = g_stage_preview_data[mission->icon];
            } else {
                WORK->image[mission->icon] = heap;
                heap += (out[1] * out[2] * 2 + 31) & -32;
            }
            MENU.heap = heap;
        }
        texture_set_page(15);
        g_scroll_plane = 163;
        scroll_load_texture(256, 96, 2307, 1, WORK->image[mission->icon]);
        WORK->score->points = mission->points;
        WORK->score->best = g_mission_win_counts[id] << 16 | g_mission_play_counts.plays[id];
        WORK->lines = text_wrap_lines(mission->text[LANG], WORK->line, -1, 0);
        mission_text_parse_line_colors(WORK->line, WORK->kind, WORK->lines);
        for (i = 0; i < WORK->lines; i++)
            mission_text_remap_buttons(WORK->line[i]);
        WORK->scroll = 0.0f;
        WORK->speed = 0.0f;
        WORK->ready = 0;
        if (g_mission_play_counts.plays[id] > 0)
            WORK->ready = 1;
    }
    if (win->handle < 0) {
        win->handle = menu_window_open(&win->box, 0, -2, g_match_pads[0]);
        win->state = 0;
    } else if (WORK->cur != WORK->shown) {
        Window *hint = &WORK->window[2];

        if (hint->handle >= 0 && (hint->state == 2 || hint->state == 1)) {
            menu_window_close(WORK->window[2].handle);
            WORK->ready = 0;
        }
    }
    if (win->state != 2)
        return;
    if (!MENU.slide) {
        unsigned held = g_match_pads[0]->held;
        unsigned pressed;
        int n;

        speed = WORK->speed;
        if (speed == 0.0f) {
            if (held & 0x2000)
                speed = -0.25f;
            else if (held & 0x1000)
                speed = 0.25f;
        }
        if (speed != 0.0f) {
            WORK->scroll += speed;
            if (WORK->scroll - math_floor(WORK->scroll) == 0.0f)
                speed = 0.0f;
        }
        n = math_floor(WORK->scroll);
        if (n < 0) {
            WORK->scroll = 0.0f;
            speed = 0.0f;
        } else if (n >= WORK->lines - 8) {
            n = WORK->lines - 8;
            if (n < 0)
                n = 0;
            WORK->scroll = n;
            speed = 0.0f;
            WORK->ready = 1;
        }
        WORK->speed = speed;
        pressed = g_match_pads[0]->pressed;
        if (0x240 & pressed) {
            if (!WORK->ready) {
                if (WORK->scroll - math_floor(WORK->scroll) == 0.0f) {
                    WORK->scroll += 8.0f;
                    if (WORK->scroll >= WORK->lines - 8) {
                        n = WORK->lines - 8;
                        if (n < 0)
                            n = 0;
                        WORK->scroll = n;
                        WORK->ready = 1;
                    }
                }
            } else {
                g_mission_stage_setup = *(Stage *)mission->stage_setup;
                strcpy(g_mission_title_text, mission->name[LANG]);
                g_mission_notice_prize.points = mission->cost;
                if (FLAGS(mission) != 17) {
                    int wins = g_mission_win_counts[id];

                    if (wins < 5) {
                        int bonus = mission->cost * (6.0f - (wins + 1)) / 10.0f;

                        bonus = (bonus + 9) / 10 * 10;
                        g_mission_notice_prize.points += bonus;
                        if (!wins) {
                            int bonus = g_mission_play_counts.plays[id] * (mission->cost / 20.0f + 5.0f);

                            bonus = (bonus + 9) / 10 * 10;
                            g_mission_notice_prize.points += bonus;
                        }
                    }
                }
                if (FLAGS(mission) == 15) {
                    if (WORK->cur >= 2)
                        g_mission_notice_bonus = 60;
                    else
                        g_mission_notice_bonus = 30;
                } else {
                    g_mission_notice_bonus = 0;
                }
                if (page->extra) {
                    if (mission_is_unlocked(g_mission_save, book->count - 2)) {
                        if (!mission_is_unlocked(g_mission_save, book->count - 1))
                            g_mission_notice_prize.points += 100;
                        else
                            g_mission_notice_prize.points += 200;
                    }
                }
                g_mission_notice_id = id;
                g_mission_notice_page = page->notice_page;
                g_mission_notice_number = WORK->cur + 1;
                if (id == book->count - 1)
                    g_mission_notice_is_last = 1;
                else
                    g_mission_notice_is_last = 0;
                n = g_mission_play_counts.plays[id] + 1;
                if (n > 0xffff)
                    n = 0xffff;
                g_mission_play_counts.plays[id] = n;
                MENU.state = 7;
                menu_window_close(win->handle);
                if (WORK->window[2].handle >= 0)
                    menu_window_close(WORK->window[2].handle);
                WORK->ready = 0;
            }
        } else if (pressed & 0x20) {
            menu_window_close(win->handle);
            if (WORK->window[2].handle >= 0)
                menu_window_close(WORK->window[2].handle);
            WORK->ready = 0;
            MENU.state = 1;
            MENU.unk_48 = 1;
        }
        if (speed == 0.0f && !(g_match_pads[0]->held & 0x3000)) {
            unsigned held = g_match_pads[0]->held;

            if (held & 0x488) {
                if (++WORK->cur >= page->count) {
                    WORK->cur = page->count - 1;
                } else if (!mission_is_unlocked(g_mission_save, page->id[WORK->cur])) {
                    WORK->cur--;
                } else {
                    MENU.slide = 1;
                    MENU.count = 0;
                    sound_play_se(3, 47, 0, -1);
                }
            } else if (held & 0x814) {
                if (--WORK->cur < 0) {
                    WORK->cur = 0;
                } else if (!mission_is_unlocked(g_mission_save, page->id[WORK->cur])) {
                    WORK->cur++;
                } else {
                    MENU.slide = -1;
                    MENU.count = 0;
                    sound_play_se(3, 47, 0, -1);
                }
            }
        }
    } else {
        int count = ++MENU.count;
        float dx;

        if (count == 0) {
            dx = 0.0f;
            MENU.slide = 0;
        } else {
            if (count > 0) {
                if (MENU.slide > 0)
                    dx = (-WORK->window[1].box.w + -640.0f) / 256.0f * count * count;
                else
                    dx = (640.0f + WORK->window[1].box.w) / 256.0f * count * count;
                if (win->box.x > 736.0f || win->box.x + win->box.w < -96.0f) {
                    MENU.slide = -MENU.slide;
                    MENU.count = -MENU.count;
                }
            } else {
                if (MENU.slide > 0)
                    dx = (-WORK->window[1].box.w + -640.0f) / 256.0f * count * count;
                else
                    dx = (WORK->window[1].box.w + 640.0f) / 256.0f * count * count;
            }
        }
        win->box.x = k_mission_select_box_x.x + dx;
    }
    if (WORK->shown + 1 < page->count && mission_is_unlocked(g_mission_save, page->id[WORK->shown + 1]))
        mission_draw_icon(win->box.x + win->box.w + (MENU.timer >> 1 & 14) + 24.0f, win->box.y + win->box.h / 2.0f, 700.0f, 40.0f, 40.0f, 161, 33, 1, 0xffe8e8e8, 0);
    if (WORK->shown - 1 >= 0 && mission_is_unlocked(g_mission_save, page->id[WORK->shown - 1]))
        mission_draw_icon(win->box.x - (MENU.timer >> 1 & 14) + -24.0f, win->box.y + win->box.h / 2.0f, 700.0f, 40.0f, 40.0f, 161, 33, 0, 0xffe8e8e8, 0);
    kmSetUserClipping(g_vertex_buffer_desc, 4, 0, 6, 19, 11);
    i = WORK->scroll;
    x = win->box.x + 10.0f;
    y = win->box.y - (WORK->scroll - i) * 24.0f + 53.0f;
    text_set_proportional(0);
    text_set_color(0xffe8e8e8);
    text_set_depth(700.0f);
    for (j = 0; j < 9; j++, i++, y += 24.0f) {
        if (i >= WORK->lines)
            break;
        if (j != 1) {
            sprintf(text, (char *)&k_fmt_mission_description_line, text_copy_line(buf, WORK->line[i]));
            g_text_alpha_mode = 4;
            text_printf(text, x, y, WORK->kind[i]);
        }
    }
    {
        float x, y;

        i = WORK->scroll;
        x = 10.0f + win->box.x;
        y = win->box.y - (WORK->scroll - i) * 24.0f + 53.0f;
        i++;
        y += 24.0f;
        sprintf(text, (char *)&k_fmt_mission_description_line_more, text_copy_line(buf, WORK->line[i]));
        g_text_alpha_mode = 4;
        text_printf(text, x, y, WORK->kind[i]);
    }
    text_set_proportional(0);
    mission = book->mission[page->id[WORK->shown]];
    i = text_measure((char *)&k_fmt_mission_title_measure, mission->title[LANG]);
    x = (win->box.w - i) / 2.0f;
    if (!page->extra && WORK->shown >= page->count - 2 && page->count - 2 > 0)
        text_printf((char *)&k_fmt_mission_title, win->box.x + x, win->box.y + 8.0f, 0xff00e800, mission->title[LANG]);
    else
        text_printf((char *)&k_fmt_mission_title, win->box.x + x, win->box.y + 8.0f, 0xff00e8e8, mission->title[LANG]);
    if (WORK->ready) {
        Window *hint = &WORK->window[2];
        Box *box = &hint->box;

        if (hint->handle < 0) {
            box->title = 0;
            box->item_count = 0;
            box->items = 0;
            box->w = text_measure(g_mission_press_start_texts[LANG]) + 16.0f;
            box->h = 34.0f;
            box->x = (640.0f - box->w) / 2.0f + -8.0f;
            box->y = 406.0f;
            box->opened = 0;
            box->draw = 0;
            box->centered = 1;
            box->color = 0xff800000;
            box->flags = 0;
            box->hidden = 0;
            WORK->window[2].handle = menu_window_open(box, 0, -2, g_match_pads[0]);
        } else if (WORK->window[2].state == 2) {
            sprintf(text, (char *)&k_fmt_mission_start_prompt, g_mission_press_start_texts[LANG]);
            text_printf(text, box->x + 8.0f, box->y + 8.0f, 900.0f, 0xffe8e8e8);
        }
    }
    if ((int)WORK->scroll > 0) {
        if (0) text_printf(0); /* dead reference: orders the registers */
        x = win->box.x + win->box.w / 2.0f;
        y = win->box.y - (MENU.timer >> 3 & 2) + 29.0f;
        text_printf((char *)&k_fmt_mission_select_up_arrow, x, y, 700.0f, 0xffe8e8e8);
    }
    if ((int)WORK->scroll + 8 < WORK->lines) {
        x = win->box.x + win->box.w / 2.0f;
        y = win->box.y + (MENU.timer >> 3 & 2) + 245.0f;
        text_printf((char *)&k_fmt_mission_select_down_arrow, x, y, 700.0f, 0xffe8e8e8);
    }
}
