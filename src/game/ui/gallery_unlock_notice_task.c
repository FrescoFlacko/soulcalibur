/* @unit 8c053480-8c0538c0 -round=zero -speed */
/* Art gallery: the notice of a new card, stage or mission. */
#include "game/sc_ui_defs.h"

typedef struct {
    int v, sel;
} Status;
typedef struct {
    int menu[3];
    float x, y, w, h;
    int opened, draw, unk_24;
    unsigned color;
    int unk_2C, flags, hidden;
} Menu;
typedef struct {
    int id;
    Menu menu;
    Status st;
    int card, stage, mission;
} Window;
typedef struct {
    char unk_00[56];
    int state, unk_3C;
} Task;
typedef struct {
    char *text[4];
    int unk_10;
} Name;
typedef struct {
    char unk_00000[0xd8214];
    int pressed;
    char unk_D8218[8];
    int active;
    char unk_D8224[16];
    int count;
    char unk_D8238[32];
    char *lines[2040];
    char text[1];
} Sub;
typedef struct {
    char unk_000000[0x2c8000];
    char sub[1];
} Work;
extern Task *g_task_current;
extern Work *g_work_ram;
extern int g_system_language;
extern char *g_unlock_notice_special_art_texts[], *g_unlock_notice_art_card_texts[],
    *g_unlock_notice_stage_texts[], *g_unlock_notice_mission_texts[];
extern Name g_mission_place_table[];
extern char k_fmt_unlock_notice_text_setup[];
extern char *strcat(char *, char *);
extern int sprintf(char *buf, char *fmt, ...);
extern int text_wrap_lines(char *, char **, int, int);
extern char *text_copy_line(char *, char *);
extern int menu_window_open(Menu *, int, int, int);
extern void menu_window_close(int);
extern Status menu_window_update(int, float);
extern void midi_toggle_pause(void), bgm_play(int), bgm_stop(void);
extern void task_destroy(Task *, int);
extern void text_set_font(int), text_set_color(unsigned), text_set_depth(float);
extern void text_printf(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
#define SUB ((Sub *)(g_work_ram->sub + ofs))
/* Announces something new in the gallery: a card, a stage or a mission. */
void gallery_unlock_notice_task(void)
{
    Task *task = g_task_current;
    float two = 2.0f;
    Window *w = (Window *)(task + 1);
    int ofs = 0x262000;
    int time = task->state++;
    Menu *menu = &w->menu;
    int zero = 0;
    int lang;
    char *art_text = g_unlock_notice_special_art_texts[lang = g_system_language - 1];
    char *card_text = g_unlock_notice_art_card_texts[lang];
    char *stage_text = g_unlock_notice_stage_texts[lang];
    char *mission_text = g_unlock_notice_mission_texts[lang];
    Work *work = g_work_ram;
    char buffer[256];
    int i;
    float eight;
    void (*print)(float, float, char *, ...);
    if (time <= 0) {
        if (w->card >= 0) {
            if (0)
                card_text = 0; /* SHC regalloc barrier */
            _builtin_strcpy(((Sub *)(work->sub + 0x262000))->text, art_text);
            strcat(SUB->text, card_text);
        } else if (w->stage >= 0) {
            _builtin_strcpy(buffer, art_text);
            strcat(buffer, stage_text);
            if (0)
                task->state = 0; /* SHC regalloc barrier */
            sprintf(SUB->text, buffer, g_mission_place_table[w->stage].text[g_system_language - 1]);
        } else if (w->mission >= 0) {
            _builtin_strcpy(buffer, art_text);
            strcat(buffer, mission_text);
            sprintf(SUB->text, buffer,
                    g_mission_place_table[w->mission].text[g_system_language - 1]);
        }
        SUB->count = text_wrap_lines(SUB->text, SUB->lines, -1, 0);
        menu->menu[0] = zero;
        menu->menu[1] = 0;
        menu->menu[2] = zero;
        menu->w = 496.0f;
        menu->h = (float)(SUB->count * 18 + 16);
        menu->x = (SC_SCREEN_WIDTH_F - menu->w) / two;
        menu->y = 300.0f;
        menu->opened = zero;
        menu->draw = zero;
        menu->color = 0xff400000;
        menu->hidden = 0;
        menu->flags = 0;
        w->id = menu_window_open(menu, 0, -2, 0);
        SUB->active = 1;
        midi_toggle_pause();
        bgm_play(SC_BGM_UNLOCK_NOTICE);
    } else if (time == 600) {
        ((Sub *)(work->sub + ofs))->active = zero;
        menu_window_close(w->id);
        bgm_stop();
        midi_toggle_pause();
    }
    if (w->id < 0)
        return;
    w->st = menu_window_update(w->id, 900.0f);
    if (w->st.v == 0) {
        task_destroy(task, SC_TASK_END);
        return;
    }
    if (w->st.v == 2) {
        if (0)
            task->state = 0; /* SHC regalloc barrier */
        text_set_font(4);
        text_set_color(SC_COLOR_WHITE);
        text_set_depth(1000.0f);
        text_printf(k_fmt_unlock_notice_text_setup);
        i = zero;
        print = text_printf_centered;
        eight = 8.0f;
        if (SUB->count > 0)
            do {
                if (0)
                    time++; /* SHC regalloc barrier */
                print(menu->x + menu->w / two, menu->y + (float)(i * 18) + eight,
                      text_copy_line(buffer, SUB->lines[i]));
                i++;
            } while (i < SUB->count);
        if ((SUB->pressed & (SC_PAD_DIRECTIONS | SC_PAD_FACE)) && time > 60 && time < 600)
            task->state = 600;
    }
}
