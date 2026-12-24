/* @unit 8c05c1e0-8c05c520 -round=zero -speed */
/* Mission mode: leaves the map to fight, save or go back to the title. */
#include "game/sc_ui_defs.h"

#define SAVE_ASK 0 /* the steps before the map is saved */
#define SAVE_CONFIRM 1
#define SAVE_WAIT 2
#define SAVE_OPEN 3
#define SAVE_RUN 4

typedef struct {
    int mode, started;
    int unk_08[3];
    int step;
} State;
typedef struct {
    char unk_00[236];
    int language;
    char unk_F0[252];
    int save_screen_open;
} System;
typedef struct {
    unsigned short held, pressed;
} Pad;
typedef struct {
    char unk_00[16];
    float scale_x, scale_y;
} View;
extern State g_mode_work;
#define STATE g_mode_work
extern System g_system;
extern int g_mission_state_timer;
extern char g_mission_stage_setup[], k_task_name_mission_save_darken[];
typedef struct {
    char unk_000000[0x52a544];
    void *task;
} Work;
extern Work *g_work_ram;
extern void *g_task_current;
extern const char *g_mission_save_prompt_texts[][3];
extern Pad *g_match_pads[2];
extern View g_text_layout;
extern void fade_start(int, int), bgm_stop(void), sound_play_se(int, int, int, int);
extern void mission_start(void *), mode_change(int), mode_set_return_mode(int), bgm_fade_out(int);
extern void bgm_fade_in(int), menu_window_clear_all(void), mode_return_to_scene(int);
extern void task_create(int, int, void (*)(void), void *), mission_save_darken_task(void);
extern void text_reset(void), text_set_font(int), text_set_color(unsigned), text_set_depth(float);
extern void text_printf_centered(float, float, const char *, ...);
extern void save_screen_open(int, int), save_screen_update(void);

void mission_state_start_battle(void)
{
    if (!g_mission_state_timer) {
        fade_start(SC_FADE_TO_WHITE, 16);
        bgm_stop();
        sound_play_se(SC_SE_BANK_MENU, SC_SE_MISSION_START, 0, SC_SE_VOICE_ANY);
    }
    if (g_mission_state_timer > 16) {
        mission_start(g_mission_stage_setup);
        mode_change(SC_MODE_DATA_READ_INIT);
        mode_set_return_mode(SC_MODE_GAME_INIT);
    }
}

void mission_state_quit_to_title(void)
{
    if (!g_mission_state_timer) {
        fade_start(SC_FADE_TO_BLACK, 32);
        bgm_fade_out(512);
        sound_play_se(SC_SE_BANK_MENU, SC_SE_CANCEL, 0, SC_SE_VOICE_ANY);
    }
    if (g_mission_state_timer > 32) {
        bgm_stop();
        bgm_fade_in(0);
        menu_window_clear_all();
        mode_return_to_scene(SC_MODE_TITLE_INIT);
    }
}

void mission_state_save(void)
{
    int i;
    int y;
    unsigned keys;

    if (!STATE.started) {
        g_task_current = g_work_ram->task;
        task_create(SC_TASK_KIND_SELF_DRAWN, 1, mission_save_darken_task,
                    k_task_name_mission_save_darken);
    }
    text_reset();
    switch (STATE.step) {
    case SAVE_ASK:
        text_set_font(4);
        text_set_color(SC_COLOR_WHITE);
        text_set_depth(1100.0f);
        y = 160;
        for (i = 0; i < 3; i++) {
            text_printf_centered(SC_SCREEN_CENTER_X, y,
                                 g_mission_save_prompt_texts[g_system.language - 1][i]);
            /* Not y += 36: the two forms allocate registers differently. */
            y = y + 36;
        }
        keys = g_match_pads[0]->pressed;
        if (keys & SC_PAD_CANCEL) {
            STATE.mode = 1;
            sound_play_se(SC_SE_BANK_MENU, SC_SE_CANCEL, 0, SC_SE_VOICE_ANY);
        } else if (keys & SC_PAD_START) {
            STATE.step = SAVE_CONFIRM;
        }
        break;
    case SAVE_CONFIRM:
        STATE.step = SAVE_WAIT;
        sound_play_se(SC_SE_BANK_MENU, SC_SE_DECIDE_1P, 0, SC_SE_VOICE_DECIDE_1P);
        break;
    case SAVE_WAIT:
        STATE.step = SAVE_OPEN;
        break;
    case SAVE_OPEN:
        save_screen_open(0, 0);
        STATE.step = SAVE_RUN;
        break;
    case SAVE_RUN:
        if (g_system.save_screen_open) {
            save_screen_update();
            g_text_layout.scale_x = g_text_layout.scale_y = 1.0f;
        } else {
            STATE.mode = 1;
        }
        break;
    }
}
