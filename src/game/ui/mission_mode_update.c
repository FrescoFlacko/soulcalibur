/* @unit 8c05caa0-8c05e9a0 @fill NOP:00 -round=zero -speed */
/* Mission mode: the story messages, the text windows, unlocked places, and loading. */
#include "game/sc_ui_defs.h"

#define DIALOG_FONT 4
#define DIALOG_LINE_HEIGHT 18
#define DIALOG_LETTER_WIDTH 12
#define DIALOG_MARGIN 16 /* both sides together */
#define DIALOG_TEXT_MARGIN 8.0f
#define DIALOG_DEPTH 700.0f
#define DIALOG_COLOR 0xd0202060
#define NOTICE_COLOR 0xff202060
#define NOTICE_TEXT_DEPTH 2101.0f
#define CHOICE_TEXT_DEPTH 2201.0f
#define CHOICE_WIDTH 280.0f
#define CHOICE_HEIGHT 52.0f
#define CHOICE_Y 320.0f
#define BLINK_COLOR 0xffe80000
#define BLINK_FRAMES 180
#define GATE_MESSAGE_FRAMES 540
#define FAREWELL_MIN_FRAMES 300 /* before a button may end it */
#define MAX_POINTS_SHOWN 999999
#define MAX_POINTS_WON 65535
#define PLACE_COUNT 20
#define MISSION_COUNT 200
#define FLAG_BIT_MASK 31 /* bit number inside a flag word */
#define MISSION_WORK 0x262000 /* the mission mode's part of the work memory */
#define LETTER_NEWLINE 10
#define LETTER_RETURN 13
#define LETTER_SPACE 32
#define STAGE_PICTURE_WIDTH 256.0f
#define STAGE_PICTURE_HEIGHT 96.0f
#define ICON_TEXTURE_SIZE 64.0f

#define TEXT_ORANGE 1 /* a first character that sets the colour of a line */
#define TEXT_YELLOW 2
#define RESULT_ASK 0 /* the steps of the result screen, in notice->reload */
#define RESULT_READ 1
#define RESULT_CHOOSE 2
#define RESULT_CLOSE_CHOICE 3
#define RESULT_PAY_OUT 4
#define RESULT_CLOSE_QUESTION 5
#define RESULT_DONE 6

#define STORE_QUEUE 0xE0000000 /* the store queues, which write to the graphics chip */
#define QUEUE_OFFSET 0x3FFFFFF /* address bits a store queue keeps */
#define QUEUE_AREA 0xFC000000 /* the bits kept in the write pointer */

typedef struct {
    int title;
    int count;
    int items;
    float x;
    float y;
    float w;
    float h;
    int opened;
    int draw;
    int centered;
    unsigned color;
    int unk_2C;
    int flags;
    int hidden;
} Panel;
typedef struct {
    int win;
    int state;
    int unk_08;
    Panel panel;
} Dialog;
typedef struct {
    char unk_000[0x54];
    Dialog dialog;
    char unk_098[0x124 - 0x98];
    char *line[256];
    int lines;
    char unk_528[0x544 - 0x528];
    int task;
} Work;
typedef struct {
    char pad_000000[0x2C8000];
    char work[1];
} Net;
typedef struct {
    int state;
    int timer;
    char unk_08[0xC];
    int unk_14;
} Menu;
typedef struct {
    unsigned short held;
    unsigned short pressed;
} Pad;
typedef struct {
    char unk_00[18];
    short wait;
} Task;
typedef struct {
    char unk_00[4];
    signed char glyph[4];
} Glyphs;
extern Net *g_work_ram;
extern Menu g_mode_work;
extern int g_system_language;
extern int g_system_tick;
extern int g_task_current;
extern int g_mission_farewell_shown;
typedef struct {
    char *text[4];
} Lines;
extern Lines g_mission_chaos_gate_texts;
extern Lines g_mission_farewell_texts;
extern Pad *g_match_pads[];
extern char k_task_name_mission_fade_from_black[];
extern char k_fmt_farewell_text_line[];
extern char k_fmt_farewell_press_start_button[];
extern int g_command_button_display;
extern int g_main_player_side;
extern Glyphs g_cmdlist_button_glyphs;
extern char k_button_mark_chars[];
extern int menu_window_open(Panel *panel, int a, int b, Pad *pad);
extern void menu_window_close(int win);
extern Task *task_create(int id, int clear, void (*run)(void), char *name);
extern void mission_fade_from_black_task(void);
extern void sound_play_se(int, int, int, int);
extern void bgm_play(int);
extern void cmdlist_build_button_glyphs(int);
extern void text_set_font(int);
extern void text_set_proportional(int);
extern void text_set_color(unsigned);
extern void text_set_depth(float);
extern void text_printf(char *fmt, ...);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern float text_measure(char *fmt, ...);
char *text_copy_line(char *to, char *from);
int text_wrap_lines(char *text, char **line, int width, int font);
int text_line_length(char *s);
typedef struct {
    int v, sel;
} Status;
typedef struct {
    int handle;
    Status st;
    char unk_0C[56];
} Window;
typedef struct {
    char unk_00[16];
    Window window[4];
} Screen;
typedef struct {
    int unk_00, plays;
    char unk_08[2];
    short page, x, y;
    char unk_10[504];
    unsigned short count[206];
    char at, step;
} Flags;
typedef struct {
    char *name;
    char unk_04[104];
} Chara;
extern int g_mission_page_slide;
extern int g_mission_page_slide_count;
extern int g_mission_page_index;
extern float g_mission_cursor_x, g_mission_cursor_y;
extern float g_text_depth, g_text_scale_x, g_text_scale_y;
extern float k_mission_window_depths[];
extern Flags g_mission_save;
extern Chara g_character_profile_table[];
extern void (*g_mission_state_table[])(void);
extern char k_fmt_mission_hud_points[], k_fmt_mission_hud_character_name[];
extern Status menu_window_update(int id, float z);
extern void task_run_all(void);
#define SCREEN ((Screen *)(g_work_ram->work + 0x262000))
#define DIGIT(x, y, no) mission_draw_icon(x, y, 100.0f, 64.0f, 32.0f, no, 36, 0, 0xffffffff, 1)

typedef struct {
    char pad_0000[0x5C30];
    int character;
    char pad_5C34[0x100];
    int opponent_side;
    char pad_5D38[0x787A - 0x5D38];
    unsigned short gamepad_pressed;
} Player;

extern int g_mission_state_timer;
extern Player *g_main_player;
extern void ending_load_start(Player *p);
extern int ending_load_poll(void);
extern void ending_play_bgm(Player *p);
extern void ending_load_script(int a);
extern int ending_update(void);
extern void mode_change(int n);

typedef struct {
    char pad_00[0x58];
    unsigned int a[1];
    unsigned int b[8];
} Bits;

#define prefetch(p) _builtin_prefetch(p)
#define QACR0 (*(unsigned *)0xff000038)
#define QACR1 (*(unsigned *)0xff00003c)

typedef struct {
    unsigned pcw, isp, tsp, tcw;
    unsigned color, offset;
    unsigned pad[2];
} Header;
typedef struct {
    unsigned pcw;
    float x0, y0, z0;
    float x1, y1, z1;
    float x2, y2, z2;
    float x3, y3;
    int unk_30;
    int uv0, uv1, uv2;
} Sprite;
typedef struct {
    char pad_00[28];
    unsigned addr;
    char pad_20[32];
} Tex;

extern unsigned *g_vertex_buffer_desc;
extern Tex g_texture_table[];
extern int render_pack_uv16(float u, float v);
extern void menu_draw_bevel_box(float x, float y, float w, float h, float z, unsigned color);

typedef struct {
    signed char reload, finished, mission, to_ending;
    int prize, bonus;
    int win;
    int id;
    short place, step;
    Panel panel;
    Status st;
    int answer;
    char *line[16];
    int lines;
    char text[1];
} Notice;
typedef struct {
    int handle;
    Panel panel;
    Status st;
} Box;
typedef struct {
    int sel, timer;
    Box box[2];
    char text[1];
} Choice;
typedef struct {
    char unk_00[12];
    Pad *pad;
    char unk_10[96];
    int unk_70, unk_74;
} Game;
typedef struct {
    char unk_000[576];
    int load_done;
    char unk_244[60];
    int load_request;
} Boot;
typedef struct {
    char unk_00[224];
    char text[1];
} Texts;
typedef struct {
    char unk_00[40];
    unsigned color;
} Frame;
typedef struct {
    int state, unk_04, unk_08;
    Frame *frame;
} Entry;
extern int g_system_game_frame;
extern int g_match_result;
extern int g_round_winner_side;
extern int g_mission_defeat_count;
extern Notice g_mission_notice;
extern Game g_match;
extern int g_pause_menu_handle;
extern Texts *g_battle_mode_work;
extern Boot g_system;
extern Lines g_mission_result_earned_formats;
extern Lines g_mission_result_prize_formats;
extern Lines g_mission_result_continue_formats;
extern char k_str_mission_to_ending_tag[];
extern char g_mission_entry_tag[];
extern void menu_window_free(int);
extern Entry *menu_window_get(int id);
extern int archive_read_file(int, int, int, int, int, int *);
extern void strcpy(char *, char *);
extern void sprintf(char *, char *, ...);
extern float math_sin_angle16(int);

void mission_state_ending(void);
void mission_draw_icon(float x, float y, float z, float w, float ht, int no, int pal, int flip,
                       unsigned color, int mode);

/* Shows the message that the Chaos Gate has opened: a window with red and yellow flashing text for three seconds,
 * then white text with the mission music, for nine seconds in all. */
void mission_state_chaos_gate_message(void)
{
    char text[256];
    Dialog *dialog = &((Work *)(g_work_ram->work + MISSION_WORK))->dialog;
    int i;
    int length;
    int widest;
    unsigned color;
    Task *task;
    if (g_mode_work.timer == 0) {
        ((Work *)(g_work_ram->work + MISSION_WORK))->lines =
            text_wrap_lines(g_mission_chaos_gate_texts.text[g_system_language - 1],
                            ((Work *)(g_work_ram->work + MISSION_WORK))->line, -1, 0);
        /* First frame: wrap the text and size the window to its longest line. */
        dialog->panel.title = 0;
        dialog->panel.count = 0;
        dialog->panel.items = 0;
        widest = 0;
        for (i = 0; i < ((Work *)(g_work_ram->work + MISSION_WORK))->lines; i++) {
            length = text_line_length(((Work *)(g_work_ram->work + MISSION_WORK))->line[i]);
            if (widest < length)
                widest = length;
        }

        dialog->panel.w = (float)((widest * DIALOG_LETTER_WIDTH) + DIALOG_MARGIN);
        dialog->panel.h =
            (float)((((Work *)(g_work_ram->work + MISSION_WORK))->lines * DIALOG_LINE_HEIGHT) +
                    DIALOG_MARGIN);
        dialog->panel.x = (SC_SCREEN_WIDTH_F - dialog->panel.w) / 2.0f;
        dialog->panel.y = 300.0f;
        dialog->panel.opened = 0;
        dialog->panel.draw = 0;
        dialog->panel.centered = 1;
        dialog->panel.color = DIALOG_COLOR;
        dialog->panel.flags = 1;
        dialog->panel.hidden = 0;

        dialog->win = menu_window_open(&dialog->panel, 0, -2, g_match_pads[0]);
        dialog->state = 1;
        g_task_current = ((Work *)(g_work_ram->work + MISSION_WORK))->task;
        task = task_create(SC_TASK_KIND_SELF_DRAWN, 1, mission_fade_from_black_task,
                           k_task_name_mission_fade_from_black);
        task->wait = GATE_MESSAGE_FRAMES;
        sound_play_se(SC_SE_BANK_MENU, SC_SE_MISSION_NOTICE, 0, SC_SE_VOICE_ANY);
    }
    if (dialog->state == 2) {
        if (g_mode_work.timer < BLINK_FRAMES)
            color = (g_mode_work.timer & 4) ? (BLINK_COLOR) : (SC_COLOR_YELLOW);
        else
            color = SC_COLOR_WHITE;
        text_set_font(DIALOG_FONT);
        text_set_color(color);
        text_set_depth(DIALOG_DEPTH);
        for (i = 0; i < ((Work *)(g_work_ram->work + MISSION_WORK))->lines; i++)
            text_printf_centered(
                dialog->panel.x + (dialog->panel.w / 2.0f),
                (dialog->panel.y + ((float)(i * DIALOG_LINE_HEIGHT))) + DIALOG_TEXT_MARGIN,
                text_copy_line(text, ((Work *)(g_work_ram->work + MISSION_WORK))->line[i]));
    }
    if (g_mode_work.timer == BLINK_FRAMES)
        bgm_play(SC_BGM_MISSION);
    if (g_mode_work.timer > GATE_MESSAGE_FRAMES) {
        menu_window_close(dialog->win);
        g_mode_work.state = SC_MISSION_STATE_POPUP_MENU;
    }
}

void mission_state_farewell_message(void)
{
    char text[256];
    int i;
    Dialog *dialog = &((Work *)(g_work_ram->work + MISSION_WORK))->dialog;
    if (g_mode_work.timer == 0) {
        ((Work *)(g_work_ram->work + MISSION_WORK))->lines =
            text_wrap_lines(g_mission_farewell_texts.text[g_system_language - 1],
                            ((Work *)(g_work_ram->work + MISSION_WORK))->line, -1, 0);
        dialog->panel.title = 0;
        dialog->panel.count = 0;
        dialog->panel.items = 0;
        dialog->panel.w = 520.0f;
        dialog->panel.h =
            (float)((((Work *)(g_work_ram->work + MISSION_WORK))->lines * DIALOG_LINE_HEIGHT) +
                    DIALOG_MARGIN);
        dialog->panel.x = (SC_SCREEN_WIDTH_F - dialog->panel.w) / 2.0f;
        dialog->panel.y = (SC_SCREEN_HEIGHT_F - dialog->panel.h) / 2.0f;
        dialog->panel.opened = 0;
        dialog->panel.draw = 0;
        dialog->panel.centered = 1;
        if (0)
            dialog = 0; /* SHC regalloc barrier */
        dialog->panel.color = DIALOG_COLOR;
        dialog->panel.flags = 1;
        dialog->panel.hidden = 0;
        dialog->win = menu_window_open(&dialog->panel, 0, -2, g_match_pads[0]);
        dialog->state = 1;
        g_mission_farewell_shown = 1;
    }
    if (dialog->state == 2) {
        text_set_font(DIALOG_FONT);
        text_set_color(SC_COLOR_WHITE);
        text_set_depth(DIALOG_DEPTH);
        text_set_proportional(0);
        text_printf_centered(
            dialog->panel.x + (dialog->panel.w / 2.0f), dialog->panel.y + DIALOG_TEXT_MARGIN,
            text_copy_line(text, ((Work *)(g_work_ram->work + MISSION_WORK))->line[0]));
        for (i = 1; i < ((Work *)(g_work_ram->work + MISSION_WORK))->lines; i++)
            text_printf(k_fmt_farewell_text_line, dialog->panel.x + DIALOG_TEXT_MARGIN,
                        (dialog->panel.y + ((float)(i * DIALOG_LINE_HEIGHT))) + DIALOG_TEXT_MARGIN,
                        text_copy_line(text, ((Work *)(g_work_ram->work + MISSION_WORK))->line[i]));
    }
    if (g_mode_work.timer > FAREWELL_MIN_FRAMES) {
        if (g_match_pads[0]->pressed & SC_PAD_START) {
            menu_window_close(dialog->win);
            g_mode_work.state = SC_MISSION_STATE_POPUP_MENU;
            if (0)
                dialog->win = 0; /* SHC regalloc barrier */
            if (1)
                ;
            else
                return;
        } else {
            g_mode_work.timer--;
            if (16 < (g_system_tick & 63))
                text_printf_centered(SC_SCREEN_CENTER_X,
                                     (dialog->panel.y + dialog->panel.h) + 16.0f,
                                     k_fmt_farewell_press_start_button, 700.0f, SC_COLOR_WHITE);
        }
    }
}

void mission_state_ending(void)
{
    Player *player = g_main_player;
    int mode = g_mission_state_timer;
    int save;

    if (mode == 0) {
        save = player->opponent_side;
        player->opponent_side = 0;
        ending_load_start(player);
        player->opponent_side = save;
        return;
    }
    if (mode == 1) {
        if (ending_load_poll() == 0) {
            (*(volatile int *)&g_mission_state_timer)--;
            return;
        }
        ending_load_script(player->character);
        ending_play_bgm(player);
        return;
    }
    if (ending_update())
        mode_change(SC_MODE_MISSION_INIT);
}

/* Runs one frame of the mission mode: its windows, its tasks and the step of the current state, then draws the
 * points and the character's name. The ending has the frame to itself. */
void mission_mode_update(void)
{
    int busy = 0;
    int state;
    int i;
    int points;
    int handle;
    float one;

    one = 1.0f;
    g_text_scale_x = one;
    g_text_scale_y = one;
    state = g_mode_work.state;
    if (state == SC_MISSION_STATE_ENDING) {
        mission_state_ending();
        g_mission_state_timer++;
        return;
    }
    for (i = 0; i < 4; i++) {
        if ((handle = SCREEN->window[i].handle) >= 0) {
            SCREEN->window[i].st = menu_window_update(handle, k_mission_window_depths[i]);
            if (!SCREEN->window[i].st.v)
                SCREEN->window[i].handle = -1;
        }
    }
    if (g_mode_work.state == SC_MISSION_STATE_QUIT_TO_TITLE)
        busy = 1;
    task_run_all();
    g_mission_state_table[state]();
    if (state != g_mode_work.state) {
        g_mission_state_timer = 0;
        g_mission_page_slide = 0;
        g_mission_page_slide_count = 0;
    } else
        g_mission_state_timer++;
    /* Keep the place on the map for the save file. */
    if (!busy) {
        switch (g_mode_work.state) {
        case SC_MISSION_STATE_POPUP_MENU:
        case SC_MISSION_STATE_MOVE_CURSOR:
        case SC_MISSION_STATE_POPUP_WAIT:
            g_mission_save.x = (short)g_mission_cursor_x;
            g_mission_save.y = (short)g_mission_cursor_y;
            g_mission_save.page = g_mission_page_index;
            break;
        }
    }
    points = g_mission_save.plays;
    if (points > MAX_POINTS_SHOWN)
        points = MAX_POINTS_SHOWN;
    text_printf(k_fmt_mission_hud_points, SC_COLOR_WHITE, 200.0f, points);
    DIGIT(488.0f, 428.0f, 165);
    DIGIT(552.0f, 428.0f, 166);
    DIGIT(616.0f, 428.0f, 167);
    DIGIT(680.0f, 428.0f, 168);
    text_set_proportional(1);
    text_printf_centered(88.0f, 50.0f, k_fmt_mission_hud_character_name, SC_COLOR_WHITE, 200.0f,
                         g_character_profile_table[g_main_player->character].name);
    text_set_proportional(0);
    DIGIT(44.0f, 58.0f, 165);
    DIGIT(108.0f, 58.0f, 166);
    DIGIT(172.0f, 58.0f, 167);
    DIGIT(236.0f, 58.0f, 168);
    g_text_depth = 2000.0f;
}

char *text_copy_line(char *to, char *from)
{
    char *start = to;
    char letter;
    while ((letter = *(from++)) != 0) {
        if ((letter == LETTER_RETURN) || (letter == LETTER_NEWLINE))
            break;
        *(to++) = letter;
    }

    *to = 0;
    return start;
}

/* Splits text into lines no wider than width pixels (a negative width: only at line feeds) and stores the start of
 * each line in line[]. Returns the number of lines.
 *
 * The text is changed in place: a line that was wrapped ends with a carriage return instead of a space. Text that
 * was wrapped before can be wrapped again, because the carriage returns become spaces first. */
int text_wrap_lines(char *text, char **line, int width, int font)
{
    float limit;
    int count;
    char *start;
    char *space;
    char *here;
    char letter;
    space = start = text;
    count = 0;
    limit = (float)width;
    if (0)
        text++; /* SHC regalloc barrier */
    if ((text == 0) || ((*text) == 0))
        return 0;
    if (limit < 0.0f)
        limit = 1000000.0f;
    text_set_font(DIALOG_FONT);
    if (0)
        space++; /* SHC regalloc barrier */
    text_set_proportional(font);
    while ((letter = *(text++)) != 0) {
        here = text - 1;
        if (0)
            start++; /* SHC regalloc barrier */
        if (0)
            space = start; /* SHC regalloc barrier */
        if (letter == LETTER_RETURN) {
            *(text - 1) = LETTER_SPACE;
            letter = LETTER_SPACE;
        }
        if (letter == LETTER_SPACE) {
            if (0)
                *here = 13; /* SHC regalloc barrier */
            *here = 0;
            /* Measure from the start of the line to this space; too long means the line ends at the space before. */
            if (text_measure(start) > limit) {
                *here = LETTER_SPACE;
                *(line++) = start;
                count++;
                if (space != start) {
                    *space = LETTER_RETURN;
                    text = space + 1;
                } else {
                    *here = LETTER_RETURN;
                    space = text;
                }
                start = text;
            } else {
                *here = LETTER_SPACE;
                space = here;
            }
        } else if (letter == LETTER_NEWLINE) {
            /* A line feed always ends the line. */
            *(line++) = start;
            space = (start = text);
            count++;
        }
    }
    text_set_proportional(0);
    return count;
}

void mission_text_remap_buttons(char *text)
{
    int alt = g_command_button_display;
    Glyphs *glyphs = &g_cmdlist_button_glyphs;
    char *marks = k_button_mark_chars;
    if (alt)
        cmdlist_build_button_glyphs(g_main_player_side);
    marks = k_button_mark_chars;
    glyphs = &g_cmdlist_button_glyphs;
    while ((((*text) != 0) && ((*text) != LETTER_NEWLINE)) && ((*text) != LETTER_RETURN)) {
        int code = *text;
        switch (code) {
        case -128:

        case -127:

        case -126:

        case -125:
            if (alt == 0)
                *text = marks[code - (-128)];
            else
                *text = glyphs->glyph[code - (-128)] & 223;
            break;
        }

        text++;
    }
}

void mission_text_parse_line_colors(char **lines, int *line_color, int count)
{
    while (count-- > 0) {
        switch (**lines) {
        case TEXT_ORANGE:
            *lines += 1;
            *line_color = 0xffe88b17;
            do {
                break;
            } while (1);
            break;
        case TEXT_YELLOW:
            *lines += 1;
            *line_color = SC_COLOR_YELLOW;
            do {
                break;
            } while (1);
            break;
        case -16:
            *lines += 1;
            *line_color = 1;
            break;
        default:
            *line_color = SC_COLOR_WHITE;
            break;
        }
        line_color++;
        lines++;
    }
}

int text_line_length(char *text)
{
    char *end = text;
    while (((*end) != 0) && ((*end) != LETTER_NEWLINE))
        end++;

    return end - text;
}

void mission_set_place_flag(Bits *bits, int place, int on)
{
    int word_index;

    if (place >= 0 && place < PLACE_COUNT) {
        word_index = place >> 5;
        place = 1 << (place & FLAG_BIT_MASK);
        if (on)
            bits->a[word_index] |= place;
        else
            bits->a[word_index] &= ~place;
    }
}

int mission_is_place_open(Bits *bits, int place)
{
    int word_index;

    if (place >= 0 && place < PLACE_COUNT) {
        word_index = place >> 5;
        place = 1 << (place & FLAG_BIT_MASK);
        word_index = bits->a[word_index] & place;
    } else
        word_index = 0;
    return word_index != 0;
}

void mission_set_unlock_flag(Bits *bits, int mission, int on)
{
    int word_index;

    if (mission >= 0 && mission < MISSION_COUNT) {
        word_index = mission >> 5;
        mission = 1 << (mission & FLAG_BIT_MASK);
        if (on)
            bits->b[word_index] |= mission;
        else
            bits->b[word_index] &= ~mission;
    }
}

int mission_is_unlocked(Bits *bits, int mission)
{
    int word_index;

    if (mission >= 0 && mission < MISSION_COUNT) {
        word_index = mission >> 5;
        mission = 1 << (mission & FLAG_BIT_MASK);
        word_index = bits->b[word_index] & mission;
    } else
        word_index = 0;
    return word_index != 0;
}

void mission_draw_stage_picture(float x, float y, float z, float scale)
{
    float left, top, width, height;
    unsigned *write_place;
    Header *header;
    Sprite *sprite;
    register unsigned end;

    width = scale * STAGE_PICTURE_WIDTH;
    height = scale * STAGE_PICTURE_HEIGHT;
    left = x - width / 2.0f;
    top = y - height / 2.0f;
    write_place = g_vertex_buffer_desc;
    QACR0 = QACR1 = *write_place >> 24;
    header = (Header *)((*write_place & QUEUE_OFFSET) | STORE_QUEUE);
    header->pcw = SC_PCW_SPRITE_PAIR;
    header->isp = SC_ISP_SPRITE_GREATER;
    header->tsp = 0x2081806d;
    header->tcw = (g_texture_table[163].addr >> 3 & SC_TCW_ADDRESS) | 0x1c000000;
    header->color = SC_COLOR_WHITE;
    header->offset = 0;
    prefetch(header);
    sprite = (Sprite *)(header + 1);
    sprite->pcw = SC_TA_VERTEX_END;
    sprite->z0 = sprite->z1 = sprite->z2 = z;
    sprite->x0 = left;
    sprite->y0 = top;
    sprite->x1 = left + width;
    sprite->y1 = top;
    sprite->x2 = left + width;
    sprite->y2 = top + height;
    sprite->x3 = left;
    sprite->y3 = top + height;
    sprite->uv0 = 0;
    sprite->uv1 = 0x3f800000;
    sprite->uv2 = render_pack_uv16(1.0f, 0.375f);
    prefetch(sprite);
    prefetch((char *)sprite + SC_CACHE_LINE);
    sprite++;
    end = QUEUE_AREA;
    end &= *write_place;
    end |= (unsigned)sprite & QUEUE_OFFSET;
    *write_place = end;
    menu_draw_bevel_box(left - 4.0f, top - 4.0f, width + 8.0f, height + 8.0f, z - 10.0f,
                        SC_COLOR_WHITE);
}

void mission_draw_icon(float x, float y, float z, float width, float height, int texture_index,
                       int palette, int flip, unsigned color, int mode)
{
    unsigned *write_place;
    Header *header;
    Sprite *sprite;
    register unsigned end;

    x -= width / 2.0f;
    y -= height / 2.0f;
    write_place = g_vertex_buffer_desc;
    write_place += 2;
    QACR0 = QACR1 = *write_place >> 24;
    header = (Header *)((*write_place & QUEUE_OFFSET) | STORE_QUEUE);
    header->pcw = SC_PCW_SPRITE_PAIR_TRANSLUCENT;
    header->isp = SC_ISP_SPRITE_GREATER;
    header->tcw = (g_texture_table[texture_index].addr >> 3 & SC_TCW_ADDRESS) | palette << 21 |
                  SC_TCW_PALETTE_4BIT;
    header->color = color;
    header->offset = 0;
    switch (mode) {
    case SC_ICON_ALPHA:
        header->tsp = 0x949180db;
        break;
    case SC_ICON_SHADE:
        header->tsp = 0x0c9180db;
        break;
    case SC_ICON_ADD:
        header->tsp = 0x849180db;
        break;
    }
    prefetch(header);
    sprite = (Sprite *)(header + 1);
    sprite->pcw = SC_TA_VERTEX_END;
    sprite->z0 = sprite->z1 = sprite->z2 = z;
    sprite->x0 = x;
    sprite->y0 = y;
    sprite->x1 = x + width - 0.0f;
    sprite->y1 = y;
    sprite->x2 = x + width - 0.0f;
    sprite->y2 = y + height - 0.0f;
    sprite->x3 = x;
    sprite->y3 = y + height - 0.0f;
    if (flip == 0) {
        sprite->uv0 = 0;
        sprite->uv1 = render_pack_uv16((width - 0.0f) / ICON_TEXTURE_SIZE, 0.0f);
        sprite->uv2 = render_pack_uv16((width - 0.0f) / ICON_TEXTURE_SIZE,
                                       (height - 0.0f) / ICON_TEXTURE_SIZE);
    } else {
        sprite->uv0 = render_pack_uv16((width - 0.0f) / ICON_TEXTURE_SIZE, 0.0f);
        sprite->uv1 = 0;
        sprite->uv2 = render_pack_uv16(0.0f, (height - 0.0f) / ICON_TEXTURE_SIZE);
    }
    prefetch(sprite);
    prefetch((char *)sprite + SC_CACHE_LINE);
    sprite++;
    end = QUEUE_AREA;
    end &= *write_place;
    end |= (unsigned)sprite & QUEUE_OFFSET;
    *write_place = end;
}

void mission_request_data_load(void)
{
    int aligned;
    g_system.load_done = 0;
    aligned = (((int)g_work_ram) + SC_ALIGN_32) & ~SC_ALIGN_32;
    g_system.load_request = archive_read_file(9, 0, 0, aligned, 0, &g_system.load_done);
}

void mission_notice_init(void)
{
    Notice *notice = &g_mission_notice;
    notice->reload = 0;
    notice->finished = 0;
    notice->win = -1;
    notice->st.v = SC_WINDOW_FREE;
    notice->id = 0;
    notice->lines = text_wrap_lines(g_battle_mode_work->text, notice->line, -1, 0);
}

void mission_notice_close(void)
{
    Notice *notice = &g_mission_notice;
    int win = notice->win;
    if (win >= 0)
        menu_window_free(win);
    notice->win = -1;
    if ((notice->finished == 0) || (notice->to_ending == 0))
        return;
    strcpy(g_mission_entry_tag, k_str_mission_to_ending_tag);
    notice->to_ending = 0;
}

/* Shows the rule of the mission in a window during the fight. The window follows the pause menu while that is
 * open, and otherwise appears before the round starts and closes when the fight does. */
void mission_notice_update(void)
{
    char text[256];
    Notice *notice = &g_mission_notice;
    Game *match = &g_match;
    int old_state = notice->id;
    Entry *entry = 0;
    int i;
    int handle;
    int win;
    if (match->unk_74 == 24)
        return;
    if (notice->reload) {
        notice->reload = 0;
        notice->lines = text_wrap_lines(g_battle_mode_work->text, notice->line, -1, 0);
    }
    handle = g_pause_menu_handle;
    win = notice->win;
    if (handle >= 0) {
        /* Follow the pause menu. */
        entry = menu_window_get(handle);
        if ((entry->state) != old_state) {
            switch (entry->state) {
            case SC_WINDOW_OPENING:
            open:
                notice->panel.title = 0;

                notice->panel.count = 0;
                notice->panel.items = 0;
                notice->panel.opened = 0;
                notice->panel.draw = 0;
                notice->panel.color = NOTICE_COLOR;
                notice->panel.flags = 0;
                notice->panel.hidden = 0;
                notice->panel.w = 544.0f;
                notice->panel.h = (float)((notice->lines * DIALOG_LINE_HEIGHT) + DIALOG_MARGIN);
                notice->panel.x = (SC_SCREEN_WIDTH_F - notice->panel.w) / 2.0f;
                notice->panel.y = 290.0f;
                notice->win = menu_window_open(&notice->panel, 0, -2, match->pad);
                break;

            case SC_WINDOW_CLOSING:
                menu_window_close(notice->win);
                break;
            }
        }
        if (entry)
            notice->id = entry->state;
    } else {
        handle = match->unk_74;
        if (((handle == 0) || (handle == 4)) && (match->unk_70 == 1)) {
            if (win < 0)
                goto open;
            if (0) {
                text_set_font(4);
                notice->id = handle;
            } /* SHC regalloc barrier */
        } else if ((handle == 1) && (win >= 0)) {
            if ((notice->st.v == SC_WINDOW_ACTIVE) || (notice->st.v == SC_WINDOW_OPENING))
                menu_window_close(win);
        } else
            notice->id = 0;
    }
    win = notice->win;
    if (win >= 0) {
        /* Draw the window and its lines. */
        notice->st = menu_window_update(win, SC_WINDOW_DEPTH_FRONT);
        if (notice->st.v == SC_WINDOW_FREE)
            notice->win = -1;
        else if (notice->st.v == SC_WINDOW_ACTIVE) {
            text_set_color(SC_COLOR_WHITE);
            text_set_font(DIALOG_FONT);
            text_set_depth(NOTICE_TEXT_DEPTH);
            for (i = 0; i < notice->lines; i++)
                text_printf_centered(SC_SCREEN_CENTER_X,
                                     (notice->panel.y + ((float)(i * DIALOG_LINE_HEIGHT))) +
                                         DIALOG_TEXT_MARGIN,
                                     text_copy_line(text, notice->line[i]));
        }
    }
}

/* The result screen of a won mission. Normally it adds the prize to the player's points and says so. When busy is
 * set, the player is first asked whether to stop with the prize or go on for twice as much. Returns 1 while that
 * question is open, 2 to go on and 3 to stop.
 *
 * notice->reload is the step, one of RESULT_*. */
int mission_result_update(int busy)
{
    char text[256];
    Notice *notice;
    Choice *choice;
    int result;
    int i, value, extra;
    int state;
    char *line_text;
    unsigned short *count;
    unsigned color;
    Entry *slot;

    if (0) {
        notice = &g_mission_notice;
        goto draw;
    } /* SHC regalloc barrier */
    if (0)
        extra = 0; /* SHC regalloc barrier */
    notice = &g_mission_notice;
    if (busy == 0 && g_match_result != 2)
        return 0;
    if (0)
        extra = 0; /* SHC regalloc barrier */
    if (busy != 0 && g_main_player_side != g_round_winner_side)
        return 0;
    choice = (Choice *)g_work_ram;
    if (state = notice->reload, busy == 0) {
        result = 0;
        if (state == 0) {
            notice->reload = RESULT_READ;
        open:
            /* Pay out: the prize, and a bonus for every win after the fifth. */
            g_mission_save.plays += notice->prize;
            g_mission_save.at = notice->place;
            g_mission_save.step = notice->step;
            notice->finished = 1;
            if (notice->bonus) {
                extra = g_mission_defeat_count - 5;
                if (extra > 0) {
                    extra *= notice->bonus;
                    g_mission_save.plays += extra;
                    notice->prize += extra;
                }
            }
            /* Count the win. */
            count = &g_mission_save.count[notice->mission];
            extra = *count + 1;
            if (extra > MAX_POINTS_WON)
                extra = MAX_POINTS_WON;
            *count = extra;
            extra = g_mission_save.plays;
            if (0)
                value = 0; /* SHC regalloc barrier */
            if (extra > MAX_POINTS_SHOWN)
                extra = MAX_POINTS_SHOWN;
            sprintf(notice->text, g_mission_result_earned_formats.text[g_system_language - 1],
                    notice->prize, extra);
            notice->lines = text_wrap_lines(notice->text, notice->line, -1, 0);
            notice->panel.title = 0;
            notice->panel.count = 0;
            notice->panel.items = 0;
            notice->panel.opened = 0;
            notice->panel.draw = 0;
            notice->panel.color = NOTICE_COLOR;
            notice->panel.flags = 0;
            notice->panel.hidden = 0;
            notice->panel.w = 424.0f;
            notice->panel.h = (float)(notice->lines * DIALOG_LINE_HEIGHT + DIALOG_MARGIN);
            notice->panel.x = (SC_SCREEN_WIDTH_F - notice->panel.w) / 2.0f;
            notice->panel.y = 320.0f;
            notice->win = menu_window_open(&notice->panel, 0, -2, g_match_pads[0]);
        }
    } else {
        switch (state) {
        case RESULT_ASK:
            /* The question... */
            sprintf(notice->text, g_mission_result_prize_formats.text[g_system_language - 1],
                    notice->prize, notice->prize * 2);
            notice->lines = text_wrap_lines(notice->text, notice->line, -1, 0);
            notice->panel.title = 0;
            notice->panel.count = 0;
            notice->panel.items = 0;
            notice->panel.opened = 0;
            notice->panel.draw = 0;
            notice->panel.color = NOTICE_COLOR;
            notice->panel.flags = 0;
            notice->panel.hidden = 0;
            notice->panel.w = 496.0f;
            notice->panel.h = (float)(notice->lines * DIALOG_LINE_HEIGHT + DIALOG_MARGIN);
            notice->panel.x = (SC_SCREEN_WIDTH_F - notice->panel.w) / 2.0f;
            notice->panel.y = 220.0f;
            notice->win = menu_window_open(&notice->panel, 0, -2, g_match_pads[0]);
            /* ...and the two answers, side by side. */
            choice->box[0].panel.title = 0;
            choice->box[0].panel.count = 0;
            choice->box[0].panel.items = 0;
            choice->box[0].panel.opened = 0;
            choice->box[0].panel.draw = 0;
            choice->box[0].panel.color = NOTICE_COLOR;
            choice->box[0].panel.flags = 0;
            choice->box[0].panel.hidden = 0;
            choice->box[0].panel.w = CHOICE_WIDTH;
            choice->box[0].panel.h = CHOICE_HEIGHT;
            choice->box[0].panel.x = 310.0f - choice->box[0].panel.w;
            choice->box[0].panel.y = CHOICE_Y;
            choice->box[0].handle = -1;
            choice->box[1].panel.title = 0;
            choice->box[1].panel.count = 0;
            choice->box[1].panel.items = 0;
            choice->box[1].panel.opened = 0;
            choice->box[1].panel.draw = 0;
            choice->box[1].panel.color = NOTICE_COLOR;
            choice->box[1].panel.flags = 0;
            choice->box[1].panel.hidden = 0;
            choice->box[1].panel.w = CHOICE_WIDTH;
            choice->box[1].panel.h = CHOICE_HEIGHT;
            choice->box[1].panel.x = 330.0f;
            choice->box[1].panel.y = CHOICE_Y;
            choice->box[1].handle = -1;
            line_text = choice->text;
            sprintf(line_text, g_mission_result_continue_formats.text[g_system_language - 1],
                    notice->prize * 2, notice->prize);
            text_wrap_lines(line_text, &notice->line[notice->lines], -1, 0);
            notice->reload = RESULT_READ;
            choice->sel = 0;
            choice->timer = 0;
            result = 1;
            break;
        case RESULT_READ:
            if (choice->timer++ == 150) {
                choice->box[0].handle =
                    menu_window_open(&choice->box[0].panel, 0, -2, g_match_pads[0]);
                if (1)
                    ;
                else
                    goto draw;
                choice->box[1].handle =
                    menu_window_open(&choice->box[1].panel, 0, -2, g_match_pads[0]);
            }
            if (choice->box[0].st.v == SC_WINDOW_ACTIVE)
                notice->reload = RESULT_CHOOSE;
            result = 1;
            break;
        case RESULT_CHOOSE:
            value = g_main_player->gamepad_pressed;
            i = choice->sel;
            if (value & SC_PAD_DECIDE) {
                notice->reload = RESULT_CLOSE_CHOICE;
                menu_window_close(choice->box[choice->sel == 0].handle);
                menu_window_close(notice->win);
                choice->timer = 0;
                sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, SC_SE_VOICE_DECIDE_1P);
            } else if (value & SC_PAD_LEFT)
                choice->sel = 0;
            else if (value & SC_PAD_RIGHT)
                choice->sel = 1;
            if (i != choice->sel)
                sound_play_se(SC_SE_BANK_MENU, SC_SE_CURSOR_1P, 0, SC_SE_VOICE_CURSOR_1P);
            result = 1;
            break;
        case RESULT_CLOSE_CHOICE:
            if (choice->timer++ == 90) {
                menu_window_close(choice->box[choice->sel].handle);
                if (choice->sel)
                    notice->reload = RESULT_PAY_OUT;
                else
                    notice->reload = RESULT_CLOSE_QUESTION;
            }
            result = 1;
            break;
        case RESULT_PAY_OUT:
            break;
        case RESULT_CLOSE_QUESTION:
            if (choice->box[choice->sel].handle < 0) {
                notice->reload = RESULT_DONE;
                if (choice->sel == 0) {
                    notice->prize *= 2;
                    notice->answer = 2;
                } else
                    notice->answer = 3;
            }
            result = 1;
            break;
        case RESULT_DONE:
            result = notice->answer;
            break;
        }
        if (notice->reload < RESULT_DONE) {
            /* Draw the answers; the chosen one pulses, faster after the choice. */
            for (i = 0; i <= 1; i++) {
                if (choice->box[i].handle < 0)
                    continue;
                slot = menu_window_get(choice->box[i].handle);
                if (slot == 0 || slot->frame == 0) {
                    choice->box[i].handle = -1;
                    choice->box[i].st.v = SC_WINDOW_FREE;
                    continue;
                }
                if (choice->sel == i) {
                    extra = g_system_game_frame;
                    if (notice->reload >= RESULT_CLOSE_CHOICE)
                        extra <<= 1;
                    if (0)
                        notice->panel.x = 640.0f; /* SHC regalloc barrier */
                    extra = (int)(math_sin_angle16(extra * 0xf0000 / 360) * 48.0f + 128.0f);
                    color = SC_COLOR_WHITE;
                    slot->frame->color = (extra << 8 | extra) | SC_COLOR_OPAQUE;
                } else {
                    color = 0xff8b8b8b;
                    slot->frame->color = 0xff002020;
                }
                choice->box[i].st = menu_window_update(choice->box[i].handle, 2200.0f);
                if (choice->box[i].st.v == SC_WINDOW_FREE) {
                    choice->box[i].handle = -1;
                    continue;
                }
                if (choice->box[i].st.v == SC_WINDOW_ACTIVE) {
                    text_set_font(DIALOG_FONT);
                    text_set_depth(CHOICE_TEXT_DEPTH);
                    for (value = 0; value < 2; value++) {
                        text_set_color(color);
                        text_printf_centered(
                            choice->box[i].panel.x + choice->box[i].panel.w / 2.0f,
                            choice->box[i].panel.y + (float)(value * DIALOG_LINE_HEIGHT) +
                                DIALOG_TEXT_MARGIN,
                            text_copy_line(text, notice->line[notice->lines + i * 2 + value]));
                    }
                }
            }
        }
        if (notice->reload == RESULT_PAY_OUT) {
            notice->reload = RESULT_CLOSE_QUESTION;
            goto open;
        }
    }
draw:
    value = notice->win;
    if (value >= 0) {
        notice->st = menu_window_update(value, SC_WINDOW_DEPTH_FRONT);
        if (notice->st.v == SC_WINDOW_FREE)
            notice->win = -1;
        else if (notice->st.v == SC_WINDOW_ACTIVE) {
            text_set_font(DIALOG_FONT);
            text_set_color(SC_COLOR_WHITE);
            text_set_depth(NOTICE_TEXT_DEPTH);
            for (value = 0, line_text = text; value < notice->lines; value++)
                text_printf_centered(SC_SCREEN_CENTER_X,
                                     notice->panel.y + (float)(value * DIALOG_LINE_HEIGHT) +
                                         DIALOG_TEXT_MARGIN,
                                     text_copy_line(line_text, notice->line[value]));
        }
    }
    return result;
}
