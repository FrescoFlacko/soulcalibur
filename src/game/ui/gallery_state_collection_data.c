/* @unit 8c056dc0-8c057540 @fill NOP:00 -round=zero -speed */
/* Art gallery: how much of the collection is complete. */
#include "game/sc_ui_defs.h"

typedef struct {
    char *name[4];
    int (*check)(int);
    int arg;
} Item;
typedef struct {
    char *title[4];
    Item *items;
} Group;
typedef struct {
    int state;
    int timer;
    char pad_08[0xC];
    int count;
} Menu;
typedef struct {
    char pad_00[0xEC];
    int lang;
} System;
typedef struct {
    unsigned short held;
    unsigned short pressed;
} Pad;
typedef struct {
    char pad_00000[0xD820C];
    int spawn_arrows;
    char pad_D8210[0x24];
    int body_lines;
    char pad_D8238[0x20];
    char *line[747];
    int cur;
    int shown;
    int count;
    int head_lines;
    int fade;
    Item *item[8][32];
    Group *group[8];
    char text[32][128];
    char buf[1];
} Work;
typedef struct {
    char pad_000000[0x2C8000];
    char work[1];
} Net;

extern Menu g_mode_work;
extern System g_system;
extern Net *g_work_ram;
extern Pad *g_match_pads[2];
extern Group k_collection_data_groups[7];
extern char k_fmt_gallery_text_line[];
extern char k_fmt_collection_data_title[];
extern void fade_start(int, int);
extern void sound_play_se(int, int, int, int);
extern int text_wrap_lines(char *, char **, int, int);
extern void text_copy_line(char *, char *);
extern char *strcat(char *, char *);
extern void text_set_font(int);
extern void text_set_depth(float);
extern void text_set_color(unsigned);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern void text_printf(char *fmt, ...);
extern void scroll_draw(void);

#define WORK ((Work *)(g_work_ram->work + 0x262000))

/* A report on what the player has unlocked, one group per page. Only groups with at least one unlocked item get a
 * page. A page fades out before the next one is laid out and fades in. */
void gallery_state_collection_data(void)
{
    Item *item;
    Item **list;
    char *buffer;
    int current;
    int column, found;
    int i;
    Work *w;
    float x;
    int j;
    int key;
    int alpha;
    int right;
    float y;

    if (g_mode_work.timer == 0) {
        /* First frame: collect the unlocked items of every group. */
        column = 0;
        for (i = 0; i < sizeof(k_collection_data_groups) / sizeof(k_collection_data_groups[0]);
             i++) {
            item = k_collection_data_groups[i].items;
            found = 0;
            while (item->name[g_system.lang - 1]) {
                if (item->check(item->arg)) {
                    WORK->item[column][found++] = item;
                }
                item++;
            }
            if (found > 0) {
                WORK->item[column][found] = 0;
                WORK->group[column] = &k_collection_data_groups[i];
                column++;
            }
        }
        WORK->group[column] = 0;
        WORK->count = column;
        WORK->cur = 0;
        WORK->shown = -1;
        WORK->fade = 0;
        fade_start(SC_FADE_FROM_BLACK, 48);
    }
    if (g_mode_work.count == 0) {
        /* Input, only while a page is fully visible. */
        current = WORK->cur;
        if (WORK->fade >= 255) {
            key = g_match_pads[0]->pressed;
            if (key & SC_PAD_CANCEL) {
                g_mode_work.count = 1;
                fade_start(SC_FADE_TO_BLACK, 48);
                sound_play_se(SC_SE_BANK_MENU, SC_SE_CANCEL, 0, SC_SE_VOICE_ANY);
            } else if (key & (SC_PAD_LEFT | SC_PAD_L)) {
                if (--current < 0)
                    current = 0;
            } else if (key & (SC_PAD_RIGHT | SC_PAD_R)) {
                if (++current >= WORK->count)
                    current = WORK->count - 1;
            }
            if (WORK->cur != current) {
                WORK->cur = current;
                sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_1P, 0, SC_SE_VOICE_CURSOR_1P);
            }
        }
    } else {
        if (g_mode_work.count++ >= 48) {
            g_mode_work.state = SC_GALLERY_CATEGORY_LIST;
            WORK->spawn_arrows = 0;
            return;
        }
    }
    /* Another page was chosen: fade the old one out, then wrap the text of the new one. */
    if (WORK->cur != WORK->shown) {
        buffer = WORK->buf;
        current = WORK->cur;
        if (WORK->fade <= 0) {
            WORK->shown = current;
            WORK->head_lines =
                text_wrap_lines(WORK->group[current]->title[g_system.lang - 1], WORK->line, -1, 0);
            for (j = 0; j < WORK->head_lines; j++)
                text_copy_line(WORK->text[j + 4], WORK->line[j]);
            list = WORK->item[current];
            *buffer = 0;
            while ((item = *list++) != 0)
                strcat(buffer, item->name[g_system.lang - 1]);
            w = WORK;
            w->body_lines = text_wrap_lines(buffer, &w->line[w->head_lines], -1, 0);
            for (j = 0; j < WORK->head_lines + WORK->body_lines; j++)
                text_copy_line(WORK->text[j + 4], WORK->line[j]);
        } else
            WORK->fade -= 64;
    }
    if (WORK->fade < 255 && WORK->cur == WORK->shown)
        WORK->fade += 64;
    /* Title lines. */
    alpha = WORK->fade;
    if (alpha < 0)
        alpha = 0;
    else if (alpha > SC_COLOR_MAX)
        alpha = SC_COLOR_MAX;
    alpha <<= 24;
    y = 96.0f;
    text_set_font(4);
    text_set_depth(600.0f);
    text_set_color(alpha | 0xe8e8);
    for (j = 0; j < WORK->head_lines; j++) {
        text_printf_centered(SC_SCREEN_CENTER_X, y, WORK->text[j + 4]);
        y += 21.0f;
    }
    text_set_color(alpha | 0xe8e8e8);
    y += 25.0f;
    /* The items: one column if they fit, otherwise two. */
    found = (int)((448.0f - y) / 25.0f);
    if (found >= WORK->body_lines) {
        for (j = WORK->head_lines; j < WORK->head_lines + WORK->body_lines; j++) {
            text_printf_centered(SC_SCREEN_CENTER_X, y, WORK->text[j + 4]);
            y += 25.0f;
        }
    } else {
        right = 0;
        for (j = WORK->head_lines; j < WORK->head_lines + WORK->body_lines; j++) {
            x = right == 0 ? 100 : 336;
            text_printf(k_fmt_gallery_text_line, x, y, WORK->text[j + 4]);
            if (!right)
                right = 1;
            else {
                y += 25.0f;
                right = 0;
            }
        }
    }
    text_printf_centered(SC_SCREEN_CENTER_X, 32.0f, k_fmt_collection_data_title);
    scroll_draw();
}
