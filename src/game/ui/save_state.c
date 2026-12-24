/* @unit 8c035b20-8c036ac0 -round=zero -speed */
/* The scene that reads and writes the save file: the fade in, the opening of the screen and its state machine. */
#include "game/sc_ui_defs.h"

#define FADE_FRAMES 30
#define FIRST_LINE 140.0f /* places of the text lines on the screen */
#define SECOND_LINE 175.0f
#define THIRD_LINE 230.0f
#define FOURTH_LINE 265.0f
#define TITLE_LINE 50.0f
#define BUTTON_LINE 300.0f
#define CONFIRM_LINE 395.0f
#define LINE_COUNT 24
#define TEXT_SCALE 1.2f
#define GAMEOVER_FADE_START 120
#define GAMEOVER_FADE_RATE 0.982f
#define GAMEOVER_FRAMES 300

typedef struct {
    char pad_0000[0xB4];
    int time;
    char pad_00B8[0xD8 - 0xB8];
    int blink;
    char pad_00DC[0x114 - 0xDC];
    int tick;
    char pad_0118[0x1EC - 0x118];
    int result;
    int autosave_on;
    int file;
    int found;
    int net;
    int state;
    int timer;
    int retry;
    int busy;
    int wait;
    int settings_changed;
    int play_points;
    char pad_021C[0x2F4 - 0x21C];
    float brightness;
    char pad_02F8[0x318 - 0x2F8];
    int fade_kind;
    float fade_level;
} System;
typedef struct {
    char pad_000000[0x78C000];
    int file[4];
} Work;
typedef struct {
    char name[26];
    char end;
} Text;
typedef struct {
    char pad_0000[0x118];
    int wind_setup;
} StageInfo;
typedef struct {
    unsigned short a;
    unsigned short b;
} Flags;

typedef struct Fight Fight;
typedef struct {
    char pad_0000[0x5C30];
    int character; /* 0x5C30 */
    char pad_5C34[4];
    int costume;
} Player;
struct Fight {
    int *slot[25];
    int rule;
    char pad_0068[0xD0 - 0x68];
    int side;
    Player *player;
    char pad_00D8[4];
    int item;
    char pad_00E0[0x324 - 0xE0];
    int outcome;
};
typedef struct {
    char pad_0000[0x128];
    int flags;
} Request;

extern System g_system;
extern Fight g_match;
extern Request g_scratch_work;
extern struct {
    int move;
} g_mode_work;
extern int g_system_save_reason;
extern Flags g_system_pad_merged[];
extern int g_stage_light_sets[];
extern StageInfo *g_current_stage;
extern struct {
    Work *work;
} g_work_ram;
extern struct {
    int size;
    int unk_04;
} g_autoload_size;
extern Text g_save_prompt_text;
extern int g_save_screen_shows_points, g_gallery_points, g_save_screen_fades;
extern int g_vmu_lcd_blank_image[];
extern char *g_save_messages[];
extern char *g_vmu_slot_names[];
extern char g_save_message_text[], k_fmt_save_press_start_button[], k_fmt_points_earned[],
    k_str_points_earned_blank[], k_fmt_save_screen_text_setup[];

extern int strcat(char *a, char *b);
extern char *strcpy(char *a, char *b);
extern int sprintf(char *text, char *fmt, ...);
extern void stage_update(void);
extern void stage_light_update(int *set);
extern void stage_update_wind(int n);
extern void hud_draw_game_over(void);
extern int sound_play_announcer(int id);
extern void text_printf_centered(float x, float y, char *fmt, ...);
extern float text_get_centered_x(float x, char *fmt, ...);
extern void text_printf(char *fmt, ...);
extern void caption_set(char *text, int n, int color, float scale);
extern void caption_set_color(int n, int color);
extern void caption_show_at(float x, float y, int n);
extern void menu_init_checker_background(int a, int b, int c, unsigned int color);
extern void fade_start(int kind, int time);
extern int save_find_target_unit(int n);
extern int vmu_check_file_exists(int file, int n);
extern int save_autosave_write(int *file, int *result);
extern int save_autoload_begin(int *file, int *result);
extern int save_autoload_finish(int *file);
extern void vmu_lcd_draw_frame(int port, int n, int *icon, int unk_r7);
extern void display_adjust_install(void);
extern void scroll_draw(void);
extern void menu_draw_green_background(void);
extern void input_set_soft_reset_enabled(int n);
extern int unlock_get_reward(int item);
extern void save_add_arcade_clear(int kind);
extern int save_count_cleared_characters(void);
extern void save_unlock_stage(int n);
extern void save_unlock_inferno(void);
extern int save_is_inferno_unlocked(void);
extern void ranking_add_character(int n);
extern void unlock_notice_init(int kind, int n, Work *work, int *slot);

/* centres line n of the message table at height y */
#define DRAW(n, y)                                             \
    {                                                          \
        char *s = save_get_message(n);                         \
        caption_show_at(text_get_centered_x(320.0f, s), y, n); \
    }

int mode_gameover_run(void)
{
    System *sys;

    stage_update();
    stage_light_update(g_stage_light_sets);
    stage_update_wind(g_current_stage->wind_setup);
    sys = &g_system;
    if (sys->time > GAMEOVER_FADE_START)
        sys->brightness *= GAMEOVER_FADE_RATE;
    hud_draw_game_over();
    if (sys->time == 0)
        sound_play_announcer(SC_ANNOUNCE_GAME_OVER);
    if (sys->time >= GAMEOVER_FRAMES)
        return 1;
    return 0;
}

int save_prompt_start_button(void)
{
    if (g_system.blink)
        text_printf_centered(SC_SCREEN_CENTER_X, 360.0f, k_fmt_save_press_start_button);
    if (g_system_pad_merged[0].b & SC_PAD_START)
        return 1;
    return 0;
}

char **save_get_message_table(void)
{
    return g_save_messages;
}

char *save_get_message(int line)
{
    char **table, **message_table;

    message_table = table = save_get_message_table();
    return table[line];
}

void save_screen_open(int kind, int fade)
{
    char **line = g_save_messages;
    int i;
    if (0)
        g_save_screen_shows_points = 1; /* SHC regalloc barrier */
    if (g_system.play_points > 0) {
        g_save_screen_shows_points = 1;
        sprintf(g_save_message_text, k_fmt_points_earned, g_system.play_points);
        g_gallery_points += g_system.play_points;
        g_system.play_points = 0;
    } else {
        g_save_screen_shows_points = 0;
        sprintf(g_save_message_text, k_str_points_earned_blank);
    }
    if (0)
        g_system.play_points = kind; /* SHC regalloc barrier */
    if (0) {
        line++;
        line++;
        line++;
    } /* SHC regalloc barrier */
    if (0)
        line++; /* SHC regalloc barrier */
    for (i = 0; i < LINE_COUNT; i++)
        caption_set(*line++, i, SC_COLOR_WHITE, TEXT_SCALE);
    g_save_screen_fades = fade;
    g_system.timer = 0;
    if (kind == SC_SAVE_LOADING)
        g_system.net = 1;
    else
        g_system.net = 0;
    if (0)
        fade = g_gallery_points; /* SHC regalloc barrier */
    if (kind != SC_SAVE_WAIT)
        g_system.state = SC_SAVE_FIND_CARD;
    else
        g_system.state = kind;
    if (fade) {
        menu_init_checker_background(0, 0, 26, 0x80909090);
        if (0)
            g_gallery_points = 0; /* SHC regalloc barrier */
        fade_start(SC_FADE_FROM_BLACK, FADE_FRAMES);
    }
    g_system.result = 1;
}

/* Runs one frame of the screen that loads or saves the game, and returns 1 when it is done.
 *
 * sys->net is set for loading. The steps are those of SC_SAVE_*: look for a memory card, then load or save, show
 * the result, fade out. sys->timer counts the frames in a step and restarts when the step changes; sys->result is
 * 2 while the card is busy and 3 when it has succeeded. DRAW(n, y) shows message n. */
int save_screen_update(void)
{
    System *sys = &g_system;
    int old_state;
    int unit;
    int loading;
    int card;
    int find_frames, saved_frames, skipped_frames, loaded_frames;

    old_state = sys->state;
    unit = save_find_target_unit(0);
    loading = sys->net;
    text_printf(k_fmt_save_screen_text_setup);
    switch (sys->state) {
    case SC_SAVE_SAVING:
    case SC_SAVE_LOADING:
    case SC_SAVE_SAVE_FAILED:
    case SC_SAVE_LOAD_FAILED:
    case SC_SAVE_WAIT:
    case SC_SAVE_SAVED:
    case SC_SAVE_LOADED:
    case SC_SAVE_SKIPPED:
    case SC_SAVE_CLOSING:
        break;
    default:
        /* The memory card was changed: start again. */
        if (0)
            ; /* SHC regalloc barrier */
        if (sys->file != save_find_target_unit(0)) {
            sys->file = unit;
            sys->state = SC_SAVE_FIND_CARD;
            sys->timer = 0;
            sys->retry = 0;
        }
        break;
    }
    if (g_save_screen_shows_points && g_system_save_reason != SC_SAVE_WAIT) {
        int color;

        if (sys->tick & 2)
            color = SC_COLOR_CYAN;
        else
            color = SC_COLOR_YELLOW;
        caption_set_color(23, color);
        DRAW(23, BUTTON_LINE);
    }
    find_frames = 20;
    saved_frames = 30;
    loaded_frames = 60;
    skipped_frames = 60;
    switch (card = sys->file, sys->state) {
    case SC_SAVE_WAIT:
        if (--sys->wait < 0)
            sys->state = SC_SAVE_FIND_CARD;
        break;
    case SC_SAVE_FIND_CARD:
        if (sys->retry) {
            unit = 0;
        } else {
            DRAW(0, FIRST_LINE);
            unit = find_frames;
        }
        if (sys->timer >= unit) {
            /* Found one: write its name into the message, then load, save, or ask for a new file. */
            sys->file = save_find_target_unit(0);
            if (sys->file >= 0) {
                Text *text;

                strcpy((text = &g_save_prompt_text)->name, save_get_message(24));
                text->end = 0;
                strcat(text->name, g_vmu_slot_names[sys->file]);
                strcat(text->name, save_get_message(25));
                caption_set(text->name, 24, SC_COLOR_YELLOW, TEXT_SCALE);
                if (loading) {
                    if (vmu_check_file_exists(sys->file, 0) == 0) {
                        sys->state = SC_SAVE_LOADING;
                        sys->found = 1;
                    } else {
                        sys->state = SC_SAVE_NO_FILE;
                        sys->found = 0;
                    }
                } else {
                    sys->state = SC_SAVE_SAVING;
                }
            } else {
                sys->found = 0;
                if (loading)
                    sys->state = SC_SAVE_NO_CARD;
                else if (sys->retry == 0)
                    sys->state = SC_SAVE_NO_CARD;
                else
                    sys->state = SC_SAVE_SKIPPED;
            }
        }
        break;
    case SC_SAVE_NO_CARD:
        switch (card) {
        case -1:
            DRAW(1, TITLE_LINE);
            break;
        case -2:
            DRAW(2, TITLE_LINE);
            break;
        }
        DRAW(4, FIRST_LINE);
        DRAW(5, SECOND_LINE);
        DRAW(6, THIRD_LINE);
        DRAW(7, FOURTH_LINE);
        if (save_prompt_start_button()) {
            sys->retry = 1;
            sys->state = SC_SAVE_CLOSING;
        }
        break;
    case SC_SAVE_NO_FILE:
        DRAW(4, FIRST_LINE);
        DRAW(5, SECOND_LINE);
        DRAW(12, THIRD_LINE);
        DRAW(13, FOURTH_LINE);
        DRAW(24, CONFIRM_LINE);
        if (save_prompt_start_button())
            sys->state = SC_SAVE_SAVING;
        break;
    case SC_SAVE_SAVING:
        if (loading) {
            DRAW(21, FIRST_LINE);
        } else {
            DRAW(14, FIRST_LINE);
        }
        DRAW(24, CONFIRM_LINE);
        DRAW(20, SECOND_LINE);
        switch (sys->timer) {
        case 0:
            /* Frame 0 starts the write; after that wait for the result and clear the VMU's screen. */
            sys->result = SC_TRANSFER_BUSY;
            sys->settings_changed = 0;
            save_autosave_write(g_work_ram.work->file, &sys->result);
            break;
        default:
            switch (sys->result) {
            case 0:
            case 1:
            case SC_TRANSFER_BUSY:
                break;
            case SC_TRANSFER_DONE:
                sys->state = SC_SAVE_SAVED;
                sys->result = 1;
                if (!(sys->file & 1))
                    vmu_lcd_draw_frame(sys->file / 2, 0, g_vmu_lcd_blank_image, 0);
                break;
            default:
                sys->state = SC_SAVE_SAVE_FAILED;
                sys->result = 1;
                if (!(sys->file & 1))
                    vmu_lcd_draw_frame(sys->file / 2, 0, g_vmu_lcd_blank_image, 0);
                break;
            }
        }
        break;
    case SC_SAVE_SAVED:
        sys->retry = 1;
        DRAW(15, FIRST_LINE);
        if (sys->timer > saved_frames)
            sys->state = SC_SAVE_CLOSING;
        break;
    case SC_SAVE_SKIPPED:
        switch (card) {
        case -1:
            DRAW(1, TITLE_LINE);
            break;
        case -2:
            DRAW(2, TITLE_LINE);
            break;
        }
        DRAW(16, FIRST_LINE);
        DRAW(17, SECOND_LINE);
        if (sys->timer > skipped_frames)
            sys->state = SC_SAVE_CLOSING;
        break;
    case SC_SAVE_LOADING:
        DRAW(8, FIRST_LINE);
        DRAW(20, SECOND_LINE);
        DRAW(24, CONFIRM_LINE);
        switch (sys->timer) {
        case 0:
            /* The same for reading. */
            sys->result = SC_TRANSFER_BUSY;
            sys->settings_changed = 0;
            save_autoload_begin(g_work_ram.work->file, &sys->result);
            break;
        default:
            switch (sys->result) {
            case SC_TRANSFER_BUSY:
                break;
            case SC_TRANSFER_DONE:
                if ((g_autoload_size.size = save_autoload_finish(g_work_ram.work->file)) < 0) {
                    g_autoload_size.size = 0;
                    sys->state = SC_SAVE_LOAD_FAILED;
                } else {
                    sys->state = SC_SAVE_LOADED;
                }
                sys->result = 1;
                if (!(sys->file & 1))
                    vmu_lcd_draw_frame(sys->file / 2, 0, g_vmu_lcd_blank_image, 0);
                break;
            default:
                sys->state = SC_SAVE_LOAD_FAILED;
                sys->result = 1;
                if (!(sys->file & 1))
                    vmu_lcd_draw_frame(sys->file / 2, 0, g_vmu_lcd_blank_image, 0);
                break;
            }
        }
        break;
    case SC_SAVE_LOADED:
        sys->retry = 1;
        DRAW(9, FIRST_LINE);
        if (sys->timer > loaded_frames) {
            display_adjust_install();
            sys->state = SC_SAVE_CLOSING;
        }
        break;
    case SC_SAVE_LOAD_FAILED:
        DRAW(10, FIRST_LINE);
        DRAW(22, SECOND_LINE);
        DRAW(11, THIRD_LINE);
        if (save_prompt_start_button())
            sys->state = SC_SAVE_FIND_CARD;
        break;
    case SC_SAVE_SAVE_FAILED:
        DRAW(18, FIRST_LINE);
        DRAW(22, SECOND_LINE);
        DRAW(19, THIRD_LINE);
        if (save_prompt_start_button())
            sys->state = SC_SAVE_FIND_CARD;
        break;
    case SC_SAVE_CLOSING:
        switch (sys->timer) {
        case 0:
            /* Wait for the card, then for the fade. */
            if (sys->busy) {
                sys->timer--;
                break;
            }
            if (g_save_screen_fades) {
                fade_start(SC_FADE_TO_BLACK, FADE_FRAMES);
                break;
            }
            if (0)
                g_autoload_size.size = 0; /* SHC regalloc barrier */
            sys->state = SC_SAVE_DONE;
            sys->result = 0;
            return 1;
        default:
            if (sys->fade_kind == SC_FADE_TO_BLACK && sys->fade_level == 1.0f) {
                sys->state = SC_SAVE_DONE;
                sys->result = 0;
                display_adjust_install();
                return 1;
            }
        }
        break;
    case SC_SAVE_DONE:
        return 1;
    }
    sys->timer++;
    if (sys->state != old_state)
        sys->timer = 0;
    if (g_save_screen_fades) {
        scroll_draw();
        menu_draw_green_background();
    }
    return 0;
}

void save_autoload_start(void)
{
    save_screen_open(SC_SAVE_LOADING, 1);
}

int save_autoload_run(void)
{
    return save_screen_update();
}

void save_autosave_start(void)
{
    save_screen_open(SC_SAVE_FIND_CARD, 1);
}

int save_autosave_run(void)
{
    return save_screen_update();
}

void save_release_start(void)
{
    Request *request = &g_scratch_work;
    int kind;

    if (request->flags) {
        g_match.side = 2;
        if (request->flags & 1) {
            request->flags &= ~1;
            g_mode_work.move = SC_CHAR_INFERNO;
            goto done;
        }
        if (request->flags & 2) {
            request->flags &= ~2;
            g_mode_work.move = SC_REWARD_FEATURE | SC_FEATURE_METAL_MODE;
            goto done;
        }
    }
    if (g_match.rule == SC_RULE_ARCADE && g_match.outcome == SC_OUTCOME_MODE_CLEARED) {
        Player *player = g_match.player;
        int old, item;

        kind = -1;
        save_add_arcade_clear(player->character);
        old = unlock_get_reward(g_match.item);
        item = unlock_get_reward(save_count_cleared_characters());
        if (old != item) {
            kind = item;
        } else if (old == SC_CHAR_EDGE_MASTER && player->character == SC_CHAR_XIANGHUA &&
                   player->costume == SC_COSTUME_EXTRA && !save_is_inferno_unlocked()) {
            kind = SC_CHAR_INFERNO;
            save_unlock_inferno();
        }
        g_mode_work.move = kind;
    } else {
        g_mode_work.move = -1;
    }
done:
    input_set_soft_reset_enabled(0);
    save_screen_open(SC_SAVE_WAIT, 1);
    if (g_mode_work.move != -1) {
        int reward = g_mode_work.move;

        if (reward & SC_REWARD_STAGE) {
            kind = SC_UNLOCK_STAGE;
            save_unlock_stage(reward & SC_REWARD_ID);
        } else if (reward & SC_REWARD_FEATURE) {
            kind = SC_UNLOCK_FEATURE;
        } else {
            kind = SC_UNLOCK_CHARACTER;
            ranking_add_character(reward);
        }
        unlock_notice_init(kind, g_mode_work.move & SC_REWARD_ID, g_work_ram.work,
                           g_match.slot[g_match.side]);
        g_system.wait = 60;
    } else {
        g_system.wait = 0;
    }
}
