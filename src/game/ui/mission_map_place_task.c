/* @unit 8c0576c0-8c057dc0 -round=zero -speed */
typedef struct {
    short id;
    short unk_02;
    short x, y;
    char pad_08[0x18];
    char name[1][32];
} Entry;
typedef struct { short unk_00; short page; short x, y, z; } Spot;
typedef struct { int unk_00; short count; char pad_06[0x2A]; Spot *spot[1]; } Tab;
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
typedef struct { int state; int unk_04; } Result;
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
typedef struct { char pad_00[0x20]; float x, y, z; char pad_2C[0x14]; Marker marker; } Task;
typedef struct { char pad_00[0xEC]; int lang; char pad_F0[0x24]; int tick; } System;
typedef struct { char pad_000[0x398]; short x, y, z; } Flags;
typedef struct { short page; short x, y, z; } Place;
typedef struct { float x, y, w, h, z; } Box;
extern Menu g_mode_work;
extern Task *g_task_current;
extern Flags g_mission_save;
extern System g_system;
extern char k_fmt_mission_window_label[], k_fmt_mission_new_mark[], k_fmt_mission_new_mark_measure[];
extern void sound_play_se(int, int, int, int);
extern int strlen(char *);
extern int mission_is_place_open(Flags *f, int id);
typedef void Draw(float x, float y, float z, float w, float h, int no, int pal, int flip, unsigned color, int mode);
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
    MENU.state = 9;
    sound_play_se(3, 37, 0, 5);
}

void mission_map_place_task(void)
{
    Task *task = g_task_current;
    Marker *m = &task->marker;
    float dx, dy, d, r;
    float x;
    int no;
    float w;
    float z;
    unsigned v;
    unsigned color;
    switch (MENU.state) {
    case 4:
    case 3:
        goto update;
    case 5:
    case 6:
    case 7:
        if (m->handle >= 0) {
            switch (m->res.state) {
            case 2:
            case 1:
                menu_window_close(m->handle);
                break;
            default:
                break;
            }
        }
        goto update;
    case 9:
        if (m->handle >= 0) {
            switch (m->res.state) {
            case 2:
            case 1:
                menu_window_close(m->handle);
                break;
            default:
                break;
            }
        }
        break;
    }
    dx = MENU.x + MENU.scroll - task->x;
    if (0) task++; /* SHC regalloc barrier */
    dy = MENU.y - task->y;
    d = dx * dx + dy * dy;
    r = task->z;
    r = r * r;
    if (m->handle < 0 && MENU.state != 9) {
        if (0) r++; /* SHC regalloc barrier */
        if (mission_is_place_open(&FLAGS, m->id) && d <= r) {
            int n = strlen(m->entry->name[SYS.lang - 1]);
            m->window.title = 0;
            m->window.count = 0;
            m->window.items = 0;
            m->window.w = (n + 2) * 12 + 16;
            m->window.h = 34.0f;
            m->window.x = m->entry->x - m->window.w / 2.0f + -8.0f;
            m->window.y = m->entry->y + 42;
            m->window.opened = 0;
            m->window.draw = 0;
            m->window.color = 0xff004000;
            m->window.hidden = 0;
            m->window.flags = 0;
            if (m->window.x < 8.0f)
                m->window.x = 8.0f;
            else if (m->window.x + m->window.w > 632.0f)
                m->window.x = 632.0f - m->window.w;
            if (m->window.y + m->window.h > 416.0f)
                m->window.y = m->entry->y - 58;
            if (m->hidden)
                m->window.y = 512.0f;
            m->handle = menu_window_open(&m->window, 0, -2, 0);
        }
    } else {
        switch (m->res.state) {
        case 2:
        case 1:
            if (d > r)
                menu_window_close(m->handle);
            break;
        default:
            break;
        }
    }
update:
    if (m->handle >= 0) {
        m->res = menu_window_update(m->handle, 400.0f);
        if (m->res.state == 0)
            m->handle = -1;
    }
    if (m->handle >= 0) {
        if (m->res.state == 2) {
            text_printf(k_fmt_mission_window_label, m->window.x + 18.0f, m->window.y + 8.0f, 500.0f, 0xffe8e8e8, m->entry->name[SYS.lang - 1]);
            MENU.hovered_place = m->id;
            MENU.chosen_place = m->id;
        } else if (m->res.state == 1 || MENU.state == 9) {
            MENU.hovered_place = m->id;
            MENU.chosen_place = m->id;
        }
    } else if ((MENU.state == 9 || MENU.state == 0) && r > d) {
        MENU.hovered_place = m->id;
        MENU.chosen_place = m->id;
    }
    if (!mission_is_place_open(&FLAGS, m->id))
        return;
    if (m->hidden)
        return;
    x = task->x - MENU.scroll;
    if (!(x < 0.0f) && !(x > 640.0f)) {
        no = 164;
        z = 200.0f;
        if (MENU.hovered_place != m->id) {
            if (m->dim)
                color = 0xff3ae83a;
            else
                color = 0xffe8e8e8;
            mission_draw_icon(x + -2.0f, task->y + -3.0f, z, 32.0f, 32.0f, no, 35, 0, color, 0);
            mission_draw_icon(x, task->y, 190.0f, 32.0f, 32.0f, no, 35, 0, 0xc0000000, 0);
        } else {
            v = math_sin_angle16(SYS.tick * 0xf0000 / 360) * 48.0f + 48.0f;
            v += 159;
            if (m->dim)
                color = (v >> 2) << 16 | v << 8 | v >> 2;
            else
                color = v << 16 | v << 8 | v;
            color |= 0xff000000;
            mission_draw_icon(x, task->y, z, 32.0f, 32.0f, no, 35, 0, color, 0);
        }
        if (m->is_new) {
            Box box;
            unsigned c[4];
            v = math_sin_angle16(SYS.tick * 0xf0000 / 360) * 48.0f + 48.0f;
            color = 0xc0000000;
            v = v + 136;
            color |= v << 8;
            text_printf_centered(x, task->y + -32.0f, k_fmt_mission_new_mark, z, color);
            w = text_measure(k_fmt_mission_new_mark_measure, z, color);
            box.x = x - w / 2.0f;
            box.y = task->y + -33.0f;
            box.w = w;
            box.h = 8.0f;
            box.z = 190.0f;
            c[0] = c[1] = 0x60000000;
            c[2] = c[3] = 0xff000000;
            render_gradient_box(&box, c, 2, 0x94000000);
            box.x = x - w / 2.0f;
            box.y = task->y + -25.0f;
            box.w = w;
            box.h = 8.0f;
            box.z = 190.0f;
            c[0] = c[1] = 0xff000000;
            c[2] = c[3] = 0x60000000;
            render_gradient_box(&box, c, 2, 0x94000000);
        }
    }
}
