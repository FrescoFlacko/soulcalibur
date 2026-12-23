/* @unit 8c055e20-8c056900 -round=zero -speed */
typedef struct { short id; char pad_002[198]; char *text[1]; } Entry;
typedef struct { short count; char pad_002[262]; Entry *entry[1]; } Table;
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
typedef struct { char pad_00[0xC]; float x, y, z; char pad_18[8]; float sx, sy; } Plane;
typedef struct { char pad_00[0xEC]; int lang; } System;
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
typedef struct { char pad_000000[0x2C8000]; char work[1]; } Net;
typedef struct { int state; int unk_04; } Result;

extern Menu g_mode_work;
extern Plane g_scroll_plane;
extern Net *g_work_ram;
extern System g_system;
extern char g_mission_save[];
extern int g_vertex_buffer_desc[];
extern char g_text_alpha_mode;
extern char k_fmt_card_view_text_setup[], k_fmt_gallery_text_line[], k_fmt_card_view_text_line_more[], k_fmt_card_view_scroll_up_arrow[], k_fmt_card_view_scroll_down_arrow[];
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

void gallery_state_card_view(void)
{
    float new_speed;
    float zoom;
    int j;
    int lines = MENU.picture_lines;
    float y0;
    int left;
    Table *table = MENU.table;
    Result res;
    float y;
    int held;
    float pos;
    float x;
    int i;
    int n;
    float wave;
    int color;
    unsigned more;
    int right;
    register char buf[256];
    Entry *entry = table->entry[MENU.cur];
    float speed;

    if (0 == MENU.timer) {
        MENU.win = 0;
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
        if (48 < MENU.timer) {
            unsigned pressed = WORK->pressed;
            if (pressed & 0x20) {
                switch (MENU.win) {
                case 0:
                    MENU.count = 1;
                    fade_start(6, 48);
                    break;
                case 2:
                    menu_window_close(MENU.handle);
                    MENU.win = 4;
                    break;
                default:
                    break;
                }
                sound_play_se(3, 49, 0, -1);
            } else if (pressed & 0x40) {
                switch (MENU.win) {
                case 0:
                    if (entry->text) {
                        Window *w = &WORK->window;
                        int n = WORK->lines;
                        if (n > 6)
                            n = 6;
                        w->title = 0;
                        w->item_count = 0;
                        w->items = 0;
                        w->w = 520.0f;
                        w->h = (n * 21 + 31 & -32) + 60;
                        w->x = (640.0f - w->w) / 2.0f;
                        w->y = 446.0f - w->h;
                        w->opened = 0;
                        w->draw = 0;
                        w->color = 0xd0202060;
                        w->hidden = 0;
                        w->flags = 1;
                        MENU.handle = menu_window_open(w, 0, -2, 0);
                        MENU.win = 1;
                    }
                    break;
                case 2:
                    menu_window_close(MENU.handle);
                    MENU.win = 4;
                    sound_play_se(3, 49, 0, -1);
                    break;
                }
            } else if (pressed & 0x88) {
                int cur = 1 + MENU.cur;
                for (;;) {
                    if (cur >= table->count)
                        cur = 0;
                    if (gallery_is_card_owned(g_mission_save, table->entry[cur]->id))
                        break;
                    cur += 1;
                }
                MENU.cur = cur;
                MENU.card_id = table->entry[cur]->id;
            decide:
                MENU.refresh = MENU.leaving = 1;
                fade_start(6, 48);
                MENU.count = 1;
                if (MENU.win) {
                    menu_window_close(MENU.handle);
                    MENU.win = 4;
                }
            } else if (pressed & 0x14) {
                int cur = MENU.cur - 1;
                for (;;) {
                    if (cur < 0)
                        cur = table->count - 1;
                    if (gallery_is_card_owned(g_mission_save, table->entry[cur]->id))
                        break;
                    cur -= 1;
                }
                MENU.cur = cur;
                MENU.card_id = table->entry[cur]->id;
                if (0) /* SHC regalloc barrier */
                    MENU.card_id = 0;
                goto decide;
            }
            held = WORK->held;
            if (0x200 & held) {
                if ((PLANE.sx += 0.05f) > MENU.zoom_max) {
                    PLANE.sx = MENU.zoom_max;
                    PLANE.sy = MENU.zoom_max;
                } else
                    PLANE.sy += 0.05f;
            } else if (held & 0x100) {
                if (MENU.zoom_min > (PLANE.sx -= 0.05f)) {
                    PLANE.sx = MENU.zoom_min;
                    PLANE.sy = MENU.zoom_min;
                } else
                    PLANE.sy -= 0.05f;
            }
            left = held & 0x2000;
            right = held & 0x1000;
            if (2 != MENU.win) {
                if (left)
                    PLANE.y -= 4.0f;
                else if (right)
                    PLANE.y = 4.0f + PLANE.y;
                if (0x800 & held)
                    PLANE.x -= 4.0f;
                else if (held & 0x400)
                    PLANE.x = PLANE.x + 4.0f;
                if (0.0f > PLANE.x)
                    PLANE.x = 0.0f;
                else if (PLANE.x > 640.0f)
                    PLANE.x = 640.0f;
                if (PLANE.y < 0.0f)
                    PLANE.y = 0.0f;
                else if (PLANE.y > 480.0f)
                    PLANE.y = 480.0f;
            } else {
                float pos = WORK->scroll;
                float base;
                base = math_floor(pos);
                if (pos - base == 0.0f) {
                    speed = 0.0f;
                    if (left) {
                        if (base > 0.0f)
                            speed = -0.125f;
                        else
                            speed = 0.0f;
                    } else if (right) {
                        if (base + 6.0f < WORK->lines)
                            speed = 0.125f;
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
        n = MENU.count++;
        if (48 < n) {
            switch (MENU.leaving) {
            case 0:
                fade_start(5, 48);
                MENU.state = 2;
                break;
            case 1:
                if (0 == MENU.card_id) {
                    gallery_upload_current_picture();
                    MENU.timer = -1;
                    MENU.count = -1;
                    MENU.leaving = 0;
                    fade_start(5, 48);
                } else
                    MENU.unk_4C = 1;
                break;
            }
        }
    }
    if (MENU.win) {
        res = menu_window_update(MENU.handle, 500.0f);
        MENU.win = res.state;
        if (2 == MENU.win) {
            if (6 < WORK->lines)
                more = 4;
            else
                more = 0;
            if (more)
                kmSetUserClipping(g_vertex_buffer_desc, 2, 0, 9, 19, 12);
            kmSetUserClipping(g_vertex_buffer_desc, 4, 0, 9, 19, 12);
            x = 8.0f + WORK->window.x;
            pos = WORK->scroll;
            y = WORK->window.y - (pos - math_floor(pos)) * 21.0f + 30.0f;
            y0 = y;
            i = (int)WORK->scroll;
            color = i % 8;
            text_set_color(0xffe8e8e8);
            text_set_depth(600.0f);
            text_printf(k_fmt_card_view_text_setup);
            for (j = 0; j < 7; j++, y += 21.333333f) {
                if (i >= WORK->lines)
                    break;
                if (!more || 1 != j) {
                    g_text_alpha_mode = more;
                    if (1 == WORK->kind[i])
                        text_printf_centered(320.0f, y, text_copy_line(buf, WORK->line[i]));
                    else
                        text_printf(k_fmt_gallery_text_line, x, y, text_copy_line(buf, WORK->line[i]));
                }
                if (++color >= 8)
                    color = 0;
                i++;
            }
            if (more) {
                y = y0;
                i = (int)WORK->scroll;
                color = i % 8;
                i++;
                if (++color >= 8)
                    color = 0;
                y += 21.333333f;
                g_text_alpha_mode = 4;
                if (WORK->kind[i] == 1)
                    text_printf_centered(320.0f, y, text_copy_line(buf, WORK->line[i]));
                else
                    text_printf(k_fmt_card_view_text_line_more, x, y, text_copy_line(buf, WORK->line[i]));
            }
            y = WORK->window.y + 6.0f;
            wave = MENU.timer >> 2 & 3;
            if (WORK->scroll > 0.0f)
                text_printf(k_fmt_card_view_scroll_up_arrow, 320.0f, y - wave, 600.0f);
            if (6.0f + WORK->scroll < WORK->lines)
                text_printf(k_fmt_card_view_scroll_down_arrow, 320.0f, y + wave + 156.0f, 600.0f);
        }
    }
    scroll_draw();
}
